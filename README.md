# EJM — Sistema de Gestão para Empresa Júnior

Sistema desktop para gestão de Empresa Júnior da Fatec de Capão Bonito - SP.

## Stack

| Componente | Tecnologia | Versão |
|-----------|-----------|--------|
| Backend | Ruby on Rails API Only | 7.2 |
| Tarefas Pesadas | Rust (ML, cálculos, gráficos) | — |
| Frontend | Qt C++ desktop | 5.15 |
| Gráficos | Qt Charts | 5.15 |
| Banco | SQLite | portável |
| Comunicação | gRPC | — |
| Auth | JWT + bcrypt manual | — |
| Deploy | AppImage único | ~50MB |
| Visual | Fusion style (Windows XP) | — |

## Funcionalidades

- Gestão de projetos multidisciplinares ( aprovar/reprovar/iniciar/concluir )
- Controle de diretoria com RBAC (7 cargos)
- Cadastro de colaboradores e prestadores de serviço
- Gestão de clientes e contratos
- Controle financeiro completo (entradas, saídas, saldo)
- Prospecção de clientes com ML
- Dashboard com gráficos (bar chart + pie chart)
- Filtros por status e busca textual

## Estrutura

```
EJM/
├── backend/           # Rails 7.2 API Only (SQLite)
├── rust-service/      # Rust (ML + Cálculos) — stubs gRPC
├── frontend/          # Qt 5 C++ Desktop (Qt Charts)
├── EJM-AppImage/      # Estrutura AppImage (gitignored)
├── EJM-x86_64.AppImage # Binário AppImage (~50MB)
├── docs/              # Documentação UML
│   ├── 01-ER-diagram.md
│   ├── 02-class-diagram.md
│   ├── 03-use-cases.md
│   ├── 04-arquitetura.md
│   ├── 05-sequencia-fluxos.md
│   └── 06-estrutura-diretorios.md
└── NOTAS.md           # Decisões técnicas detalhadas
```

## Setup

```bash
# Backend
cd backend && bundle install
RAILS_ENV=development bundle exec rails db:create db:migrate db:seed

# Frontend
cd frontend && mkdir -p build && cd build && cmake .. && make -j$(nproc)

# AppImage
cd .. && /tmp/appimagetool EJM-AppImage EJM-x86_64.AppImage

# Executar AppImage
./EJM-x86_64.AppImage
# ou
./EJM-x86_64.AppImage --appimage-extract-and-run
```

## Credenciais de Teste

| Usuário | RA | Senha |
|---------|-----|-------|
| Presidente | 2024001 | 123456 |
| Vice-Presidente | 2024002 | 123456 |
| Diretor Financeiro | 2024003 | 123456 |
| Diretor Técnico | 2024004 | 123456 |
| Diretor Comercial | 2024005 | 123456 |

## Documentação

Ver `docs/` para diagramas UML (ER, classes, casos de uso, sequência, arquitetura).
Ver `NOTAS.md` para decisões técnicas e contexto do projeto.
