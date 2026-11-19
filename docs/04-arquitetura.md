# Arquitetura do Sistema — EJM

```mermaid
graph TB
    subgraph "Frontend — Qt C++ Desktop"
        UI[Interface Gráfica — Fusion Style]
        GR[Gráficos — Qt Charts]
        AUTH_UI[Login — JWT Auth]
    end

    subgraph "Backend — Rails 7.2 API Only"
        API[API REST]
        BIZ[Regra de Negócio]
        JWT[JWT Auth — manual bcrypt]
    end

    subgraph "Tarefas Pesadas — Rust"
        ML[ML Prospecção]
        CALC[Cálculos Financeiros]
        GRPC_C[gRPC Client — stubs]
    end

    subgraph "Banco de Dados"
        SQ[(SQLite — portável)]
    end

    subgraph "Deploy"
        AI[AppImage ~50MB]
        LS[Local Storage — ~/.local/share/ejm/]
    end

    UI --> API
    GR --> API
    AUTH_UI --> JWT
    API --> BIZ
    API --> SQ
    GRPC_C --> ML
    GRPC_C --> CALC
    AI --> LS
    LS --> SQ
```

## Componentes

### Frontend (Qt 5 C++)
- **Interface gráfica desktop** — Fusion style (visual Windows XP)
- **Qt Charts** — bar chart (projetos), pie chart (financeiro)
- **Sidebar** com navegação e botão selecionado azul
- **Tabelas** com edição inline dos campos simples (título/valor do projeto,
  nome/RA/curso/período/horas do colaborador, dados do cliente) via `PUT`
- **Status** só muda por botão (Aprovar/Reprovar/Iniciar/Concluir)
- **Filtros** client-side (status + busca textual) em todas as listas
- **Permissões na UI** — botões desabilitados conforme o cargo; erros da API
  aparecem em `QMessageBox`
- **API configurável** por `EJM_API_URL` (padrão `http://localhost:3000/api/v1`)
- **Palette fixa** — ignora GTK do sistema via `QStyleFactory::create("Fusion")`

### Backend (Rails 7.2 API Only)
- **API REST** — endpoints para CRUD de todas entidades
- **Regra de negócio** — validações, fluxos de status
- **JWT Auth** — `JsonWebToken` encode/decode, bcrypt manual (coluna `senha_hash`)
- **SQLite** — portável, sem dependência de PostgreSQL
- **Inflections** — nomes PT-BR customizados (`colaboradores`, `diretorias`)

### Tarefas Pesadas (Rust)
- **Prospecção (implementado)** — `AnalisarDocumentos` e `GerarTags` extraem
  palavras-chave e classificam por área (Silvicultura, Sistemas Inteligentes,
  Agroindústria, Mecanização). É heurística determinística, **não** ML.
- **Rastreamento de empresa (não implementado)** — retorna
  `status = "nao_implementado"`; exigiria coletor de notícias externo.
- **Gráficos (não implementado)** — `GraficoService` responde
  `UNIMPLEMENTED`; as agregações são feitas pelo Rails (DashboardController).

### Banco de Dados
- **SQLite** — desenvolvimento e AppImage portável
- **12 migrações** — diretoria, colaboradores, áreas, clientes, projetos,
  contratos, prestador_servicos, financeiros, prospeccoes, projeto_areas
  (+ remoção da coluna `horas_disponiveis`, que era sempre zero)

### AppImage
- **Launcher** (`ejm`): copia backend para `~/.local/share/ejm/backend/` (writable)
- **AppRun**: symlink para `ejm`
- **Binário**: `ejm-frontend` (Qt compilado)
- **Squashfs**: ~50MB, gzip, 4 processors paralelos

## Fluxo de Comunicação

```
Qt Desktop → HTTP/REST → Rails API → SQLite
                   ↓
             Dashboard (gráficos Qt Charts)
```

## RBAC — Cargos da Diretoria

| Cargo | Permissões |
|-------|-----------|
| Presidente | admin (total) |
| Vice-Presidente | admin (total) |
| Diretor-Academico | cadastrar pessoas |
| Diretor-Financeiro | gerenciar financeiro |
| Diretor-Comercial | gerenciar projetos |
| Diretor-Administrativo | gerenciar projetos + financeiro |
| Diretor-Tecnico | gerenciar projetos |

## Busca textual
`BuscaTextual#busca_textual` usa `LOWER(coluna) LIKE ?` (com escape de `%`/`_`),
compatível com SQLite e PostgreSQL — SQLite não implementa `ILIKE`. Busca
parcial por nome/título/CNPJ/email em clientes, colaboradores e projetos.
Acentos não são normalizados.

## Segurança
- JWT HS256 (24h) com segredo em `EJM_JWT_SECRET` ou `secret_key_base`
- Erros de token retornam 401 com mensagem; não há stack trace vazando
- bcrypt manual (sem `has_secure_password`)
- Login via RA + senha
- RBAC aplicado no servidor (403) e refletido na UI
- SQLite local (sem exposição à internet)
- `config/master.key` não é versionado
- AppImage roda offline
