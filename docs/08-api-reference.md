# Referência da API REST

Base: `http://127.0.0.1:3000/api/v1` (configurável no Qt por `EJM_API_URL`).

## Autenticação

Todas as rotas exigem `Authorization: Bearer <token>`, exceto as marcadas
**pública**. O token é um JWT HS256 válido por 24h, obtido no login.

```http
POST /api/v1/auth/login
Content-Type: application/json

{ "ra": "2024001", "senha": "123456" }
```

```json
{
  "token": "eyJhbGciOiJIUzI1NiJ9...",
  "diretor": { "id": 1, "nome": "Ana Beatriz Silva", "ra": "2024001", "cargo": "Presidente" }
}
```

| Método | Rota | Permissão |
|--------|------|-----------|
| POST | `/auth/login` | pública |
| GET | `/auth/me` | autenticado |
| PUT | `/auth/perfil` | autenticado (própria conta) |
| POST | `/auth/criar_conta` | presidência |
| GET | `/up` | pública (health check) |

Credenciais inválidas retornam `401` com `{ "error": "RA ou senha inválidos" }`.
No Qt o erro aparece em um banner inline no card de login (o botão é
reabilitado e a senha é limpa).

`PUT /auth/perfil` aceita `nome`, `curso`, `idade`, `disponibilidade` e
`senha` em `{ "diretoria": { ... } }`. Cargo, RA e mandato não mudam.

## Formato dos erros

```json
{ "error": "Acesso restrito à diretoria comercial, técnica e presidência" }
{ "error": "RA ou senha inválidos" }
{ "errors": ["Título deve ter pelo menos 5 caracteres"] }
```

Códigos usados: `200/201/204` sucesso, `401` sem token ou token inválido,
`403` sem permissão, `404` não encontrado, `422` validação,
`503` serviço externo indisponível (rastreamento sem rede).

## Diretorias

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/diretorias` | autenticado |
| GET | `/diretorias/:id` | autenticado |
| POST | `/diretorias` | presidência |
| PUT | `/diretorias/:id` | presidência ou a própria conta |
| DELETE | `/diretorias/:id` | presidência (não pode remover a si mesmo) |

Corpo: `{ "diretoria": { "nome", "ra", "curso", "cargo", "idade", "disponibilidade", "mandato_inicio", "mandato_fim", "senha" } }`.
Cargos válidos: `Presidente`, `Vice-Presidente`, `Diretor-Academico`,
`Diretor-Financeiro`, `Diretor-Comercial`, `Diretor-Administrativo`,
`Diretor-Tecnico`.

## Colaboradores

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/colaboradores?search=` | autenticado |
| GET | `/colaboradores/:id` | autenticado |
| POST | `/colaboradores` | acadêmica/administrativa/presidência |
| PUT | `/colaboradores/:id` | acadêmica/administrativa/presidência |
| DELETE | `/colaboradores/:id` | presidência |

Resposta inclui `horas_disponiveis`, `lotado`, `projetos_count`.

## Clientes

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/clientes?search=` | autenticado |
| GET | `/clientes/:id` | autenticado |
| POST | `/clientes` | autenticado |
| PUT | `/clientes/:id` | autenticado |
| DELETE | `/clientes/:id` | presidência (sem projetos vinculados) |

CNPJ no formato `XX.XXX.XXX/XXXX-XX`.

## Projetos

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/projetos?search=&status=` | autenticado |
| GET | `/projetos/:id` | autenticado |
| POST | `/projetos` | autenticado |
| PUT | `/projetos/:id` | projetos |
| DELETE | `/projetos/:id` | projetos (só pendente/reprovado/cancelado) |
| PATCH | `/projetos/:id/aprovar` | projetos |
| PATCH | `/projetos/:id/reprovar` | projetos (`{ "motivo": "..." }`) |
| PATCH | `/projetos/:id/iniciar` | projetos |
| PATCH | `/projetos/:id/concluir` | projetos |
| POST | `/projetos/:id/alocar_prestador` | projetos |

Status: `pendente`, `aprovado`, `reprovado`, `em_andamento`, `concluido`,
`cancelado`.

## Contratos

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/contratos?status=` | autenticado |
| GET | `/projetos/:projeto_id/contratos` | autenticado |
| GET | `/contratos/:id` | autenticado |
| POST | `/contratos` ou `/projetos/:projeto_id/contratos` | projetos |
| PUT | `/contratos/:id` | projetos |

Status: `rascunho`, `ativo`, `finalizado`, `cancelado`. O valor vai como
número (não string).

## Financeiro

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/financeiros?tipo=` | autenticado |
| GET | `/projetos/:projeto_id/financeiros` | autenticado |
| GET | `/financeiros/:id` | autenticado |
| POST | `/financeiros` ou `/projetos/:projeto_id/financeiros` | financeiro |
| PUT | `/financeiros/:id` | financeiro |

`GET /financeiros` retorna `{ financeiros: [...], resumo: { entradas, saidas, saldo, total_transacoes } }`.
Tipos: `entrada`, `saida`, `despesa`, `infraestrutura`, `evento`.
`projeto_id` é opcional.

## Áreas de atuação

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/area_atuacoes` / `/:id` | autenticado |
| POST/PUT/DELETE | `/area_atuacoes(/:id)` | presidência |

## Prospecções

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/prospeccoes?status=` | autenticado |
| GET | `/prospeccoes/:id` | autenticado |
| POST | `/prospeccoes` | projetos |
| PUT | `/prospeccoes/:id` | projetos |
| POST | `/prospeccoes/:id/analisar` | projetos |
| POST | `/prospeccoes/:id/rastrear` | projetos |
| POST | `/prospeccoes/:id/converter` | projetos |
| POST | `/prospeccoes/:id/perder` | projetos |

`rastrear` consulta notícias reais (RSS) e grava `noticias` + `periodo_contrato`.
Status: `pendente`, `analisando`, `convertido`, `perdido`.

## Prestadores de serviço

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/prestador_servicos?projeto_id=&colaborador_id=` | autenticado |
| GET | `/prestador_servicos/:id` | autenticado |
| POST/PUT/DELETE | `/prestador_servicos(/:id)` | projetos |

## Painel e gráficos

| Método | Rota | Permissão |
|--------|------|-----------|
| GET | `/dashboard` | autenticado |
| GET | `/graficos` | autenticado |
| GET | `/inteligencia` | autenticado |

`/dashboard` retorna contadores e os 5 projetos recentes.

`/graficos` retorna 13 séries agregadas + `resumo`, usadas pelo painel de
decisão (16 gráficos no frontend). Todas as chaves são opcionais para o
frontend (lista vazia → card mostra "Sem dados para exibir").

```json
{
  "financeiro_mensal": [{ "chave": "2026-12", "rotulo": "Dez/26", "entradas": 0.0, "saidas": 0.0, "saldo": 0.0, "acumulado": 71600.0 }],
  "financeiro_por_tipo": [{ "chave": "entrada", "valor": 95000.0 }],
  "financeiro_por_categoria": [{ "chave": "Sem categoria", "valor": 21750.0 }],
  "financeiro_por_projeto": [{ "chave": "Manejo Florestal Sustentável - 500 hectares", "valor": 45000.0 }],
  "projetos_por_status": [{ "chave": "aprovado", "quantidade": 3, "valor": 111000.0 }],
  "projetos_por_area": [{ "chave": "Silvicultura", "quantidade": 3, "valor": 138000.0 }],
  "projetos_por_mes": [{ "chave": "2026-10", "rotulo": "Out/26", "quantidade": 4, "valor": 1234.56 }],
  "projetos_por_cliente": [{ "chave": "Cooperativa...", "quantidade": 2, "valor": 70000.0 }],
  "projetos_por_prazo": [{ "chave": "Atrasado", "quantidade": 0, "valor": 0.0 }],
  "horas_por_colaborador": [{ "chave": "Felipe Santos", "valor": 90, "disponivel": 390, "limite": 480 }],
  "colaboradores_por_curso": [{ "chave": "Sistemas Inteligentes", "quantidade": 3 }],
  "prospeccoes_por_status": [{ "chave": "pendente", "quantidade": 2 }],
  "contratos_por_status": [{ "chave": "ativo", "quantidade": 4, "valor": 100000.0 }],
  "resumo": {
    "entradas": 95000.0, "saidas": 23400.0, "saldo": 71600.0,
    "projetos": 8, "projetos_ativos": 5, "projetos_atrasados": 0,
    "valor_pipeline": 155000.0, "ticket_medio": 31250.0,
    "clientes": 5, "colaboradores": 10, "colaboradores_disponiveis": 10,
    "horas_alocadas": 600, "horas_capacidade": 4800, "ocupacao_horas": 12.5,
    "prospeccoes": 3, "prospeccoes_ativas": 3, "prospeccoes_convertidas": 0,
    "taxa_conversao": 0.0, "contratos": 6, "contratos_ativos": 4,
    "valor_contratado": 146234.5
  }
}
```

Definições das séries:

| Série | Janela / critério |
|-------|-------------------|
| `financeiro_mensal` | Últimos 12 meses; `saidas` = todos os tipos exceto `entrada`; `acumulado` reinicia no início da janela |
| `financeiro_por_tipo` | Todo o histórico, ordenado por valor |
| `financeiro_por_categoria` | Saídas com categoria preenchida (nulo vira "Sem categoria"), top 8 |
| `financeiro_por_projeto` | Entradas vinculadas a projeto, top 8 |
| `projetos_por_cliente` | Top 8 clientes por valor somado dos projetos |
| `projetos_por_prazo` | Projetos `pendente`, `aprovado` ou `em_andamento` em faixas: Atrasado, 0-30d, 31-60d, 61-90d, >90d, Sem prazo |
| `horas_por_colaborador` | Top 8 colaboradores; `disponivel = max(480 - valor, 0)` |
| `colaboradores_por_curso` | Apenas colaboradores ativos |
| `projetos_por_mes` | Últimos 12 meses por `data_criacao` (fallback `created_at`) |
| `resumo.taxa_conversao` | `convertidos / total de prospecções × 100` (0 se não houver prospecções) |
| `resumo.ticket_medio` | Média de `valor` dos projetos com valor > 0 |
| `resumo.ocupacao_horas` | `horas_alocadas / (colaboradores ativos × 480) × 100` |

## Inteligência (ML/DL)

`GET /api/v1/inteligencia` executa o motor de ML do serviço Rust
(`ejm-rust-service --inteligencia`, lendo o mesmo SQLite via `EJM_DB_PATH`)
e devolve a inferência de propensão/potencial e o cruzamento de perfis com
os alunos disponíveis. Se o binário Rust não existir ou falhar, responde
`503` com `{"error": "não foi possível gerar a inteligência: ..."}`.

```json
{
  "modelo": {
    "tipo": "Rede neural MLP 8-8-1 + similaridade de perfis (cosseno)",
    "amostras_treino": 0,
    "modo": "priors",
    "acuracia_treino": 0.0,
    "features": ["Aderência de área", "Volume de informações", "..."]
  },
  "resumo": {
    "clientes": 5, "prospeccoes": 3, "alunos_ativos": 10,
    "alunos_disponiveis": 10, "horas_disponiveis": 4040,
    "projetos_ativos": 5, "probabilidade_media": 77.8, "alta_propensao": 3
  },
  "prospeccoes": [{
    "id": 1, "cliente_id": 3, "cliente": "Serraria...", "status": "pendente",
    "probabilidade": 77.8, "nivel": "alta",
    "areas": ["Silvicultura"], "tags": "...", "noticias": "...",
    "fatores": [{ "nome": "Aderência de área", "valor": 0.9, "impacto": 1.44, "descricao": "..." }],
    "alunos_recomendados": [{
      "id": 6, "nome": "Isabela Martins", "curso": "Tecnólogo em Silvicultura",
      "periodo": 2, "aderencia": 74.2, "similaridade_area": 1.0,
      "similaridade_skills": 0.18, "horas_disponiveis": 390,
      "areas_comuns": ["Silvicultura"], "skills_comuns": ["silvicultura"],
      "justificativa": "..."
    }]
  }],
  "clientes": [{
    "id": 3, "nome": "...", "potencial": 78.6, "nivel": "alta",
    "areas": ["Silvicultura"], "projetos": 2, "projetos_ativos": 1,
    "valor_total": 70000.0, "prospeccoes": 1, "convertidas": 0,
    "alunos_recomendados": ["..."]
  }],
  "projetos": [{
    "id": 1, "titulo": "...", "cliente": "...", "status": "em_andamento",
    "valor": 45000.0, "areas": ["Silvicultura"], "horas_alocadas": 140,
    "alunos_alocados": [{ "id": 2, "nome": "...", "curso": "...", "horas": 70 }],
    "alunos_recomendados": ["..."]
  }],
  "prestacoes": {
    "por_area": [{ "area": "Silvicultura", "projetos": 4, "horas": 340, "alunos": 4 }],
    "horas_por_curso": [{ "curso": "Tecnólogo em Silvicultura", "horas": 230 }]
  },
  "alunos": [{
    "id": 6, "nome": "Isabela Martins", "curso": "Tecnólogo em Silvicultura",
    "periodo": 2, "horas_disponiveis": 390, "projetos_count": 1,
    "areas": ["Silvicultura"]
  }]
}
```

- `nivel`: `alta` (>= 65%), `media` (>= 40%) ou `baixa`.
- `modelo.modo`: `treinado` quando há pelo menos 4 prospecções rotuladas
  (`convertido`/`perdido`) das duas classes; caso contrário `priors`.
- As listas `prospeccoes` e `clientes` vêm ordenadas por probabilidade/potencial
  decrescente; `alunos` por horas disponíveis decrescentes.

## Convenções

- Datas em ISO 8601 (`2026-12-12`).
- Dinheiro sempre como **número** no JSON (o Rails serializaria `BigDecimal`
  como string; os controllers convertem com `to_f`).
- Nomes de recursos em português (`projetos`, `diretorias`, `prospeccoes`).
