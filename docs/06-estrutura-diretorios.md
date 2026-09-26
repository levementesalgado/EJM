# Estrutura de Diretórios — EJM

```
EJM/
├── backend/                    # Rails 7.2 API Only
│   ├── app/
│   │   ├── controllers/
│   │   │   ├── application_controller.rb    # JWT auth + RBAC helpers
│   │   │   └── api/v1/
│   │   │       ├── auth_controller.rb       # Login (RA + senha)
│   │   │       ├── dashboard_controller.rb  # Métricas agregadas
│   │   │       ├── projetos_controller.rb   # CRUD + status flow
│   │   │       ├── clientes_controller.rb
│   │   │       ├── colaboradores_controller.rb
│   │   │       ├── diretorias_controller.rb
│   │   │       ├── financeiros_controller.rb
│   │   │       ├── area_atuacoes_controller.rb
│   │   │       └── prospeccoes_controller.rb
│   │   ├── models/
│   │   │   ├── projeto.rb        # Status flow, scopes, associations
│   │   │   ├── diretoria.rb      # Manual bcrypt (senha=, authenticate)
│   │   │   ├── colaborador.rb
│   │   │   ├── cliente.rb
│   │   │   └── ...
│   │   └── lib/
│   │       └── json_web_token.rb  # JWT encode/decode
│   ├── config/
│   │   ├── database.yml           # SQLite (all environments)
│   │   ├── routes.rb              # namespaced api/v1
│   │   └── initializers/
│   │       └── inflections.rb     # PT-BR custom inflections
│   ├── db/
│   │   ├── migrate/               # 11 migrações
│   │   ├── seeds.rb               # 5 diretores, 10 colaboradores, etc
│   │   ├── development.sqlite3
│   │   └── schema.rb
│   ├── Gemfile
│   └── vendor/bundle/             # gitignored
│
├── rust-service/               # Rust (ML + Cálculos)
│   ├── src/
│   │   ├── main.rs
│   │   └── grpc/
│   ├── proto/                  # Arquivos .proto gRPC
│   └── Cargo.toml
│
├── frontend/                   # Qt 5 C++ Desktop
│   ├── src/
│   │   ├── main.cpp            # Fusion palette + global stylesheet
│   │   ├── mainwindow.cpp/h    # Sidebar + stacked widget
│   │   ├── loginwindow.cpp/h   # Login (RA + senha)
│   │   ├── api_client.cpp/h    # HTTP client, RequestTypeAttr enum
│   │   ├── dashboardwidget.cpp/h  # Cards + Qt Charts
│   │   ├── projetoswidget.cpp/h   # Tabela + botões status
│   │   ├── clienteswidget.cpp/h
│   │   ├── colaboradoreswidget.cpp/h
│   │   ├── prospeccaowidget.cpp/h
│   │   └── formatutils.h       # snake_case → Title Case
│   ├── CMakeLists.txt          # Qt5::Widgets Charts Network
│   └── build/                  # cmake build dir
│
├── docs/                       # Documentação UML
│   ├── 01-ER-diagram.md
│   ├── 02-class-diagram.md
│   ├── 03-use-cases.md
│   ├── 04-arquitetura.md       # Arquitetura atualizada
│   ├── 05-sequencia-fluxos.md
│   └── 06-estrutura-diretorios.md
│
├── EJM-AppImage/               # Estrutura AppImage (gitignored)
│   ├── ejm                     # Launcher script (copia backend)
│   ├── ejm-frontend            # Binário Qt compilado
│   ├── ejm.desktop
│   ├── ejm.svg
│   ├── AppRun -> ejm           # Symlink
│   ├── usr/                    # Estrutura FHS
│   └── app/                    # Backend copiado no runtime
│
├── EJM-x86_64.AppImage         # Binário AppImage (~50MB)
├── NOTAS.md                    # Decisões técnicas detalhadas
├── README.md                   # Visão geral + setup
└── .gitignore
```

## Tecnologias por Pasta

| Pasta | Tecnologia | Responsabilidade |
|-------|-----------|-----------------|
| `backend/` | Rails 7.2 API + SQLite | CRUD, auth JWT, RBAC, fluxos |
| `rust-service/` | Rust + gRPC | ML, cálculos pesados (futuro) |
| `frontend/` | Qt 5 C++ + Fusion | Desktop UI, gráficos Qt Charts |
| `docs/` | Markdown + Mermaid | Documentação UML |
| `EJM-AppImage/` | AppImage tools | Deploy portável ~50MB |

## Notas
- `EJM-AppImage/` é gitignored (contém vendor/bundle com milhares de arquivos)
- Apenas `EJM-AppImage/ejm` (launcher) é rastreado via git
- SQLite é portável (dev + AppImage), sem necessidade de PostgreSQL
- Backend é copiado para `~/.local/share/ejm/backend/` no primeiro run do AppImage
