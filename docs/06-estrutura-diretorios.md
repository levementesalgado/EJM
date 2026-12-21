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
│   │   │   ├── concerns/
│   │   │   │   └── busca_textual.rb # Busca LIKE/LOWER portátil (SQLite/PG)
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
│   │   ├── migrate/               # 13 migrações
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
│   │   ├── contratoswidget.cpp/h
│   │   ├── financeiroswidget.cpp/h
│   │   ├── diretoriawidget.cpp/h
│   │   ├── perfilwidget.cpp/h  # dados da conta logada + permissões
│   │   ├── permissoes.h       # regras de cargo espelhadas do backend
│   │   └── formatutils.h       # snake_case → Title Case, datas e moeda
│   ├── CMakeLists.txt          # Qt5::Widgets Charts Network
│   └── build/                  # cmake build dir
│
├── scripts/
│   ├── build-appimage.sh       # Monta AppDir e gera AppImage
│   └── render-docs.sh          # Renderiza os diagramas PlantUML em SVG
│
├── docs/                       # Documentação UML
│   ├── 01-ER-diagram.md        # Entidades e relacionamentos (schema real)
│   ├── 02-class-diagram.md     # Classes Rails, Rust e Qt + máquinas de estado
│   ├── 03-use-cases.md         # Casos de uso e matriz de permissões
│   ├── 04-arquitetura.md       # Containers, implantação e decisões
│   ├── 05-sequencia-fluxos.md  # Login, projetos, notícias, gráficos, perfil...
│   ├── 06-estrutura-diretorios.md
│   ├── 07-ambiente-dev.md      # Setup sem root e empacotamento
│   ├── 08-api-reference.md     # Endpoints, permissões e formatos
│   └── 09-regras-de-negocio.md # Validações, enums e regras
│
├── AppDir/                     # Estrutura AppImage (gerada)
│   ├── ejm                     # Launcher script (sobe backend + frontend)
│   ├── ejm-frontend            # Binário Qt compilado
│   ├── ejm.desktop
│   ├── ejm.svg
│   ├── AppRun -> ejm           # Symlink
│   ├── usr/                    # Estrutura FHS
│   └── app/                    # Backend copiado no runtime
│
├── EJM-x86_64.AppImage         # AppImage com Qt 5 e Ruby embutidos
├── NOTAS.md                    # Decisões técnicas detalhadas
├── README.md                   # Visão geral + setup
└── .gitignore
```

## Tecnologias por Pasta

| Pasta | Tecnologia | Responsabilidade |
|-------|-----------|-----------------|
| `backend/` | Rails 7.2 API + SQLite | CRUD, auth JWT, RBAC, fluxos |
| `rust-service/` | Rust + gRPC + rusqlite | Tags, notícias (RSS) e agregações |
| `frontend/` | Qt 5 C++ + Fusion | Desktop UI, gráficos Qt Charts |
| `docs/` | Markdown + PlantUML | Documentação UML e ambiente |
| `scripts/` | Bash + CMake | Empacotamento do AppImage |
| `AppDir/` | AppImage | Deploy portável (Qt 5 + Ruby embutidos) |

## Notas
- `AppDir/app/` e `AppDir/ejm-frontend` são gerados por `scripts/build-appimage.sh`
  e não são versionados (o backend carrega `vendor/bundle` com ~150MB).
- Apenas o launcher (`AppDir/ejm`), ícone, `.desktop` e `VERSION` são
  versionados.
- `AppDir/AppRun` é um symlink para `ejm`.
- SQLite é portável (dev + AppImage), sem necessidade de PostgreSQL
- Backend é copiado para `~/.local/share/ejm/backend/` no primeiro run do AppImage
  (as gems ficam por symlink para o runtime). Todo o estado gravável fica em
  `~/.local/share/ejm/`: `ejm.sqlite3`, `backend/`, `backend.log`, `puma.pid`,
  `jwt.secret` e `rails.secret`. Para modo portátil, use `EJM_DATA_DIR` (ex.:
  `EJM_DATA_DIR=./ejm-dados ./EJM-x86_64.run`).
- `EJM-x86_64.run` é o executável único autoextraível gerado por
  `SELFEXTRACT=1 ./scripts/build-appimage.sh`
