# Arquitetura do Sistema — EJM

> Diagramas em **PlantUML** (renderize com `plantuml` ou `scripts/render-docs.sh`).

## 1. Visão de containers

```plantuml
@startuml
skinparam componentStyle rectangle

actor "Diretoria / colaboradores" as U

package "Aplicação desktop" {
  component "Frontend Qt 5\nWidgets + Charts" as UI
  component "Launcher (ejm)\nsobe o backend e espera /up" as LAUNCHER
}

package "Backend local" {
  component "Rails 7.2 API-only\nREST + JWT + RBAC" as API
  component "Serviço Rust\ngRPC + CLI" as JOBS
  database "SQLite\nejm.sqlite3" as DB
}

cloud "Fontes externas (opcional)" {
  component "Feeds RSS\nGoogle Notícias / Bing" as RSS
}

U --> UI
LAUNCHER --> API
LAUNCHER --> UI
UI --> API : HTTP JSON\nBearer token
API --> DB
API --> JOBS : executa --rastrear
JOBS --> RSS : GET
JOBS --> DB : SELECT (read-only)
JOBS ..> API : gRPC :50051
@enduml
```

- O **Qt** só fala REST com o Rails.
- O **Rails** é a única fonte de escrita no SQLite.
- O **Rust** atende gRPC (tags, análise, gráficos, notícias) e também roda como
  CLI chamado pelo Rails; lê o SQLite apenas para agregações.
- O rastreamento de notícias depende de rede; todo o resto funciona offline.

## 2. Implantação

```plantuml
@startuml
skinparam componentStyle rectangle

node "EJM-x86_64.run / .AppImage (arquivo único)" {
  artifact "ejm (launcher)" as EJM
  artifact "ejm-frontend\nbinário Qt" as FE
  folder "app/\nRails + Gemfile.lock + gems" as APP
  folder "ruby/\nRuby 3.4 relocável" as RUBY
  folder "usr/lib + usr/plugins\nQt 5.15, Charts, Network, xcb" as QTLIB
}

node "~/.local/share/ejm (gravável)" {
  folder "runtime-VERSAO/" as RT
  folder "backend/ (cópia pequena;\ngems por symlink)" as BE
  database "ejm.sqlite3" as SQLITE
  folder "jwt.secret, rails.secret" as SECRETS
  artifact "backend.log" as LOG
}

EJM --> FE
EJM --> APP
EJM --> RUBY
FE --> QTLIB
APP --> BE
BE --> SQLITE
BE --> SECRETS
BE --> LOG
RT ..> EJM : extraído na 1ª execução
@enduml
```

- O launcher roda em `production`, gera segredos locais (`EJM_JWT_SECRET`,
  `SECRET_KEY_BASE`) e não precisa de `config/master.key`.
- O backend é copiado para um diretório gravável porque o pacote é somente
  leitura; as gems ficam por symlink para não duplicar ~150 MB.
- `EJM_FORCE_SSL=true` só deve ser usado atrás de proxy TLS.

## 3. Componentes

### Frontend (Qt 5, C++17)
- Interface desktop com estilo Fusion e paleta fixa (ignora o tema do sistema).
- `ApiClient` centraliza HTTP, token e tratamento de erro (401 → logout).
- Telas: Painel, Projetos, Clientes, Colaboradores, Prospecção, Contratos,
  Financeiro, Diretoria e **Meu Perfil**.
- Painel de decisão (`DashboardWidget`) com 8 KPIs, leitura executiva
  automática e 16 gráficos Qt Charts em cards: linhas e área (financeiro
  mensal e acumulado), donuts (tipos, status de projetos, prospecções e
  cursos), barras verticais/horizontais (valor por status, pipeline, áreas,
  prazos, clientes, contratos, despesas por categoria, receitas por projeto)
  e barras empilhadas (horas alocadas x disponíveis até 480h).
- Tema global QSS moderno (Fusion), sidebar escura com usuário logado e
  login redesenhado com aviso inline de credenciais inválidas; as telas de
  CRUD usam o mesmo tema.
- Edição inline (`PUT`) dos campos simples; status só muda por botão.
- Filtros client-side por texto e status em todas as listas.
- Permissões refletidas na UI (`permissoes.h`), espelhando o backend.
- URL da API por `EJM_API_URL`.

### Backend (Rails 7.2 API-only)
- REST JSON, autenticação JWT HS256 (24h) e senhas com bcrypt manual.
- RBAC por `before_action` no `ApplicationController`.
- Validações e regras de negócio nos models (PT-BR).
- Busca textual portátil (`LOWER ... LIKE ... ESCAPE`).
- SQLite com WAL, `foreign_keys` e índices nos filtros mais usados.
- `RastrearNoticias` chama o binário Rust por CLI (evita a gem `grpc`).
- Sem CORS (cliente desktop local) e sem exposição pública por padrão.

### Serviço Rust
- `ProspeccaoService`: `AnalisarDocumentos`, `GerarTags`, `RastrearEmpresa`.
- `GraficoService`: `GerarDadosFinanceiros`, `GerarDadosProjetos`.
- Classificação por palavras-chave (áreas da EJ), com stopwords PT-BR e
  comparação por palavra/frase inteira. **Não é ML.**
- Rastreamento de notícias por RSS público (`quick-xml`), com `reqwest`.
- Agregações por `rusqlite` em modo somente leitura (`EJM_DB_PATH`).
- Endereço gRPC configurável por `EJM_GRPC_ADDR`.

### Banco de dados
- SQLite é o banco oficial (desenvolvimento e pacote).
- 13 migrações (10 tabelas de domínio + campos de projeto + remoção de
  `horas_disponiveis` + índices).
- Schema completo em [`01-ER-diagram.md`](01-ER-diagram.md).

## 4. Fluxo de dados

```plantuml
@startuml
skinparam componentStyle rectangle

component Qt as QT
component Rails as RAILS
database SQLite as DB
component "Rust CLI" as RUST
cloud Internet as NET
component "gRPC :50051" as GRPC
component "Qt Charts" as CHARTS

QT --> RAILS : REST + JWT
RAILS --> DB : ActiveRecord
RAILS --> RUST : Open3 --rastrear
RUST --> NET : RSS
RUST --> GRPC : gRPC
RUST --> DB : SELECT read-only
RAILS --> QT : JSON
QT --> CHARTS
@enduml
```

O painel usa `GET /api/v1/graficos` (13 séries agregadas + resumo no Rails, uma requisição só) e renderiza 16 gráficos Qt Charts em um painel de decisão com KPIs e leitura executiva.
O `GraficoService` do Rust existe para clientes gRPC e é testado
separadamente; o app não paga o custo de um processo por requisição.

## 5. RBAC

Fonte de verdade: `Diretoria#admin?/pode_*` no backend.

| Cargo | Admin | Projetos/contratos | Financeiro | Pessoas |
|-------|:-----:|:------------------:|:----------:|:-------:|
| Presidente | ✅ | ✅ | ✅ | ✅ |
| Vice-Presidente | ✅ | ✅ | ✅ | ✅ |
| Diretor-Comercial | — | ✅ | — | — |
| Diretor-Tecnico | — | ✅ | — | — |
| Diretor-Financeiro | — | — | ✅ | — |
| Diretor-Administrativo | — | — | ✅ | ✅ |
| Diretor-Academico | — | — | — | ✅ |

Negado no servidor → `403 {"error": "..."}`. A UI desabilita as ações
correspondentes, mas a decisão final é sempre do servidor.

## 6. Segurança

- JWT HS256 assinado com `EJM_JWT_SECRET` (ou `secret_key_base`).
- Token inválido/expirado → `401` sem stack trace; a UI desloga.
- Senhas com bcrypt; `senha_hash` nunca é serializada (`to_json_safe`).
- `config/master.key` não é versionado; segredos locais ficam em
  `~/.local/share/ejm` com permissão `600`.
- Criação de contas em `/auth/criar_conta` exige presidência.
- SQLite local, sem exposição à internet; sem CORS habilitado.

## 7. Decisões arquiteturais

| Decisão | Motivo |
|---------|--------|
| SQLite em vez de PostgreSQL | App offline, empacotável e sem servidor externo |
| JWT em vez de sessão | Cliente desktop sem cookies |
| Qt Widgets + Charts | Interface nativa leve e gráficos prontos |
| Rust só onde agrega valor | Análise de texto, RSS e agregações; Rails fica com o CRUD |
| CLI para notícias | Evita compilar a gem `grpc` dentro do AppImage |
| AppImage/.run com Qt e Ruby | Uma única entrega; sistema precisa só de glibc/X11/GL |
