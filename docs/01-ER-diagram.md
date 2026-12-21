# Diagrama Entidade-Relacionamento — EJM

Gerado a partir de `backend/db/schema.rb` (SQLite). Os tipos são os do Rails;
`UK` = único, `FK` = chave estrangeira.

> Diagramas em **PlantUML**. Para renderizar: `plantuml docs/01-ER-diagram.md`
> (ou use `scripts/render-docs.sh` com um `plantuml.jar`).

```plantuml
@startuml
hide circle
skinparam linetype ortho

entity "diretorias" as diretorias {
  * id : integer <<PK>>
  --
  * nome : string
  * ra : string <<UK>>
  * curso : string
  * cargo : string
  idade : integer
  disponibilidade : string
  mandato_inicio : date
  mandato_fim : date
  * senha_hash : string
  created_at : datetime
  updated_at : datetime
}

entity "colaboradores" as colaboradores {
  * id : integer <<PK>>
  --
  * nome : string
  * ra : string <<UK>>
  * curso : string
  periodo : string
  skills : text
  areas_interesse : text
  horas_aacc : integer
  ativo : boolean
  created_at : datetime
  updated_at : datetime
}

entity "clientes" as clientes {
  * id : integer <<PK>>
  --
  * razao_social : string
  * cnpj : string <<UK>>
  telefone : string
  email : string
  endereco : text
  contato_responsavel : string
  created_at : datetime
  updated_at : datetime
}

entity "projetos" as projetos {
  * id : integer <<PK>>
  --
  * titulo : string
  descricao : text
  * cliente_id : integer <<FK>>
  diretoria_id : integer <<FK>>
  valor : decimal
  prazo : date
  status : string
  data_criacao : date
  data_inicio : date
  data_fim : date
  observacoes : text
  motivo_reprovacao : text
  created_at : datetime
  updated_at : datetime
}

entity "contratos" as contratos {
  * id : integer <<PK>>
  --
  * projeto_id : integer <<FK>>
  valor : decimal
  periodo_inicio : date
  periodo_fim : date
  clausulas : text
  status : string
  anexo_path : string
  created_at : datetime
  updated_at : datetime
}

entity "financeiros" as financeiros {
  * id : integer <<PK>>
  --
  projeto_id : integer <<FK>>
  * tipo : string
  * valor : decimal
  descricao : text
  * data : date
  categoria : string
  impostos : string
  descontos : string
  created_at : datetime
  updated_at : datetime
}

entity "prestador_servicos" as prestador_servicos {
  * id : integer <<PK>>
  --
  * colaborador_id : integer <<FK>>
  * projeto_id : integer <<FK>>
  horas_alocadas : integer
  data_inicio : date
  data_fim : date
  created_at : datetime
  updated_at : datetime
}

entity "area_atuacoes" as area_atuacoes {
  * id : integer <<PK>>
  --
  nome : string
  descricao : text
  created_at : datetime
  updated_at : datetime
}

entity "projeto_areas" as projeto_areas {
  * id : integer <<PK>>
  --
  * projeto_id : integer <<FK>>
  * area_atuacao_id : integer <<FK>>
  created_at : datetime
  updated_at : datetime
}

entity "prospeccoes" as prospeccoes {
  * id : integer <<PK>>
  --
  * cliente_id : integer <<FK>>
  tags : text
  noticias : text
  periodo_contrato : string
  status : string
  data_captacao : date
  observacoes_ml : text
  created_at : datetime
  updated_at : datetime
}

diretorias |o--o{ projetos : orienta
clientes ||--o{ projetos : solicita
clientes ||--o{ prospeccoes : rastreia
projetos ||--o| contratos : possui
projetos |o--o{ financeiros : gera
projetos ||--o{ prestador_servicos : aloca
colaboradores ||--o{ prestador_servicos : executa
projetos ||--o{ projeto_areas : classifica
area_atuacoes ||--o{ projeto_areas : agrupa

@enduml
```

## Entidades

| Entidade | Descrição |
|----------|-----------|
| `diretorias` | Contas que acessam o sistema (uma por membro da diretoria). `senha_hash` via bcrypt; `cargo` define as permissões. |
| `colaboradores` | Alunos cadastrados para atuar nos projetos. `areas_interesse` é texto livre (sem tabela de junção). |
| `clientes` | Empresas atendidas. `cnpj` é único. |
| `projetos` | Consultorias. Pertence a um cliente e, opcionalmente, a um diretor responsável. |
| `contratos` | Um por projeto (`has_one` no model), com período, cláusulas e status próprio. |
| `financeiros` | Lançamentos de entrada/saída/despesa/infraestrutura/evento. `projeto_id` é **opcional** (despesas da EJ). |
| `prestador_servicos` | Alocação de um colaborador em um projeto, com horas e período. |
| `area_atuacoes` | Silvicultura, Sistemas Inteligentes, Agroindústria, Mecanização. |
| `projeto_areas` | Junção N:N entre projetos e áreas. |
| `prospeccoes` | Oportunidades por cliente, com tags e notícias coletadas pelo serviço Rust. |

## Regras de integridade

- `diretorias.ra`, `colaboradores.ra`, `clientes.cnpj` são únicos.
- `projetos.cliente_id`, `contratos.projeto_id`, `prestador_servicos.*`,
  `projeto_areas.*` e `prospeccoes.cliente_id` têm chave estrangeira.
- `financeiros.projeto_id` aceita `NULL` (`belongs_to :projeto, optional: true`).
- `colaboradores.horas_aacc` é o total alocado; `horas_disponiveis` deixou de
  ser coluna (é calculada: 480 − horas alocadas).
- O SQLite roda com `foreign_keys = ON` (ver `config/database.yml`).

## Índices

| Tabela | Índices |
|--------|---------|
| `clientes` | `cnpj` (único) |
| `colaboradores` | `ra` (único) |
| `diretorias` | `ra` (único) |
| `projetos` | `cliente_id`, `diretoria_id`, `status` |
| `contratos` | `projeto_id`, `status` |
| `financeiros` | `data`, `projeto_id`, `tipo`, `(tipo, data)` |
| `prestador_servicos` | `colaborador_id`, `projeto_id` |
| `projeto_areas` | `projeto_id`, `area_atuacao_id` |
| `prospeccoes` | `cliente_id`, `status` |
