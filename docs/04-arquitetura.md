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
- **Tabelas** editáveis inline (exceto status)
- **Filtros** client-side (status + busca textual)
- **Palette fixa** — ignora GTK do sistema via `QStyleFactory::create("Fusion")`

### Backend (Rails 7.2 API Only)
- **API REST** — endpoints para CRUD de todas entidades
- **Regra de negócio** — validações, fluxos de status
- **JWT Auth** — `JsonWebToken` encode/decode, bcrypt manual (coluna `senha_hash`)
- **SQLite** — portável, sem dependência de PostgreSQL
- **Inflections** — nomes PT-BR customizados (`colaboradores`, `diretorias`)

### Tarefas Pesadas (Rust)
- **ML Prospecção** — análise de documentos, tags, tracker de empresas
- **Cálculos Financeiros** — impostos, descontos, relatórios
- **gRPC Client** — stubs compilados, aguardando integração

### Banco de Dados
- **SQLite** — desenvolvimento e AppImage portável
- **11 migrações** — diretoria, colaboradores, áreas, clientes, projetos, contratos, prestador_servicos, financeiros, prospeccoes, projeto_areas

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
| Diretor-Administrativo | gerenciar projetos |
| Diretor-Tecnico | gerenciar projetos |

## Segurança
- JWT para autenticação
- bcrypt manual (sem `has_secure_password`)
- Login via RA + senha
- SQLite local (sem exposição à internet)
- AppImage roda offline
