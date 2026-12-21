# Diagramas de Sequência — Fluxos Críticos EJM

> Diagramas em **PlantUML** (renderize com `plantuml` ou `scripts/render-docs.sh`).

## 1. Login, JWT e RBAC

```plantuml
@startuml
actor Usuário as U
participant LoginWindow as L
participant ApiClient as A
participant "Rails (AuthController)" as R
database SQLite as DB
participant MainWindow as M

U -> L : RA + senha
L -> A : login(ra, senha)
A -> R : POST /api/v1/auth/login
R -> DB : SELECT diretorias WHERE ra = ?
alt senha confere (bcrypt)
  R --> A : 200 {token (HS256, 24h), diretor}
  A --> L : loginResponse(ok)
  L --> M : loginSuccess(token) + getUserInfo()
else inválida
  R --> A : 401 {error: "RA ou senha inválidos"}
  A --> L : loginResponse(erro)
  L -> L : banner inline vermelho + limpa senha + reabilita botão
  L -> U : aviso "RA ou senha inválidos"
end

note over A, R
  Toda requisição seguinte envia
  Authorization: Bearer <token>
end note

A -> R : GET /api/v1/projetos
R -> R : authenticate_request + RBAC
alt sem permissão
  R --> A : 403 {error: "Acesso restrito..."}
  A -> M : errorOccurred (QMessageBox)
else token expirado
  R --> A : 401
  A -> M : authExpired → logout
else autorizado
  R -> DB : SELECT projetos
  R --> A : 200 [projetos]
end
@enduml
```

## 2. Aprovação, reprovação e contrato

```plantuml
@startuml
actor "Diretor(a)" as D
participant "Qt (ProjetosWidget)" as QT
participant "Rails (ProjetosController)" as R
database SQLite as DB
participant "Qt (ContratosWidget)" as CT

D -> QT : Novo Projeto...
QT -> R : POST /api/v1/projetos
R -> DB : INSERT projeto (status pendente)
R --> QT : 201 projeto

D -> QT : seleciona e clica Aprovar
QT -> R : PATCH /api/v1/projetos/:id/aprovar
R -> R : require_gerenciar_projetos!
R -> DB : UPDATE status = aprovado
R --> QT : 200 projeto

alt reprovar
  D -> QT : Reprovar
  QT -> D : pede motivo (QInputDialog)
  QT -> R : PATCH /api/v1/projetos/:id/reprovar {motivo}
  R -> DB : UPDATE status = reprovado, motivo_reprovacao
  R --> QT : 200
end

D -> QT : Iniciar / Concluir
QT -> R : PATCH /api/v1/projetos/:id/iniciar|concluir
R -> DB : UPDATE status
R --> QT : 200

D -> CT : Novo Contrato...
CT -> R : GET /api/v1/contratos (pré-carrega projetos)
CT -> R : POST /api/v1/contratos
R -> R : valida período e valor
R -> DB : INSERT contrato (rascunho)
R --> CT : 201 contrato
@enduml
```

## 3. Alocação de colaborador (limite de 480h)

```plantuml
@startuml
actor "Diretor(a)" as D
participant Qt as QT
participant "Rails (PrestadorServicosController)" as R
participant PrestadorServico as P
database SQLite as DB

D -> QT : aloca colaborador no projeto
QT -> R : POST /api/v1/prestador_servicos
R -> R : require_gerenciar_projetos!
R -> P : new(colaborador, projeto, horas)
P -> P : projeto_ativo (aprovado/em andamento)
P -> DB : SUM(horas_alocadas) das outras alocações
alt total > 480h
  P --> R : erro de validação
  R --> QT : 422 {errors: ["excede o limite..."]}
  QT -> D : QMessageBox
else dentro do limite
  R -> DB : INSERT prestador_servico
  R --> QT : 201
end
@enduml
```

## 4. Rastreamento de notícias

```plantuml
@startuml
actor "Diretor(a)" as D
participant "Qt (ProspeccaoWidget)" as QT
participant "Rails (ProspeccoesController)" as R
participant RastrearNoticias as S
participant "Rust (CLI --rastrear)" as RS
participant "Feeds RSS" as NET

D -> QT : seleciona prospecção + "Rastrear notícias"
QT -> R : POST /api/v1/prospeccoes/:id/rastrear
R -> R : require_gerenciar_projetos!
R -> S : RastrearNoticias.para(empresa)
S -> RS : Open3.capture3(bin, "--rastrear", empresa)
RS -> NET : GET Google Notícias (fallback Bing)
alt feed responde
  NET --> RS : XML RSS
  RS -> RS : parse_rss + datas RFC 822
  RS --> S : JSON {noticias, periodo, status}
  S --> R : Resultado
  R -> R : UPDATE prospeccao (noticias, periodo)
  R --> QT : 200 {noticias, prospeccao}
  QT -> D : QMessageBox com as manchetes
else rede/HTTP falha
  RS --> S : erro (stderr + código 3)
  S --> R : Resultado com erro
  R --> QT : 503 {error: "não foi possível rastrear..."}
  QT -> D : erro da API
end
@enduml
```

## 5. Painel e gráficos

```plantuml
@startuml
participant "Qt (DashboardWidget)" as QT
participant ApiClient as A
participant Rails as R
database SQLite as DB

QT -> A : refresh()
A -> R : GET /api/v1/dashboard
A -> R : GET /api/v1/graficos
R -> DB : COUNT/SUM por status, tipo, área, mês...
DB --> R : agregados
R --> A : JSON com séries
A --> QT : dashboardReceived / graficosReceived
QT -> QT : atualiza 8 KPIs, leitura executiva, tabela e 16 gráficos Qt Charts
@enduml
```

Séries de `GET /graficos`: `financeiro_mensal`, `financeiro_por_tipo`,
`financeiro_por_categoria`, `financeiro_por_projeto`, `projetos_por_status`,
`projetos_por_area`, `projetos_por_mes`, `projetos_por_cliente`,
`projetos_por_prazo`, `horas_por_colaborador`, `colaboradores_por_curso`,
`prospeccoes_por_status`, `contratos_por_status` e `resumo`.

## 6. Meu Perfil

```plantuml
@startuml
actor Usuário as U
participant PerfilWidget as P
participant ApiClient as A
participant "Rails (AuthController)" as R
database SQLite as DB

U -> P : abre "Meu Perfil"
P -> A : getPerfil()
A -> R : GET /api/v1/auth/me
R -> DB : SELECT diretoria do token
R --> A : 200 {id, nome, ra, cargo, ...}
A --> P : perfilReceived → preenche campos

U -> P : altera nome/curso/idade/disponibilidade
P -> A : atualizarPerfil(dados)
A -> R : PUT /api/v1/auth/perfil
R -> R : só permite nome, curso, idade, disponibilidade, senha
R -> DB : UPDATE própria conta
R --> A : 200 diretoria atualizada
A --> P : perfilAtualizado → recarrega e confirma
A --> A : MainWindow atualiza status e permissões
@enduml
```

## 7. Inicialização do pacote único

```plantuml
@startuml
actor Usuário as U
participant "EJM-x86_64.run" as RUN
participant "Launcher (ejm)" as L
participant "Ruby embutido" as R
participant Puma as P
participant "ejm-frontend (Qt)" as F

U -> RUN : executa o arquivo
RUN -> RUN : extrai runtime-VERSAO em ~/.local/share/ejm (1ª vez)
RUN -> L : exec AppRun
L -> L : usa ruby/ e usr/lib embutidos (se existirem)
L -> L : copia backend (gems por symlink), gera segredos
L -> R : rake db:create db:migrate (db:seed se novo)
L -> P : puma em 127.0.0.1:PORT (pidfile)
loop até 60s
  L -> P : GET /up
end
L -> F : executa com EJM_API_URL
F -> U : tela de login
U -> F : fecha a janela
L -> P : cleanup (mata o Puma)
@enduml
```
