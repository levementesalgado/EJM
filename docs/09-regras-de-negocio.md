# Regras de Negócio e Validações

Resumo do que o sistema garante hoje, com a origem no código.

## 1. Enums e valores padrão

| Model | Campo | Valores | Padrão |
|-------|-------|---------|--------|
| `Projeto` | `status` | `pendente`, `aprovado`, `reprovado`, `em_andamento`, `concluido`, `cancelado` | `pendente` |
| `Contrato` | `status` | `rascunho`, `ativo`, `finalizado`, `cancelado` | `rascunho` |
| `Financeiro` | `tipo` | `entrada`, `saida`, `despesa`, `infraestrutura`, `evento` | — |
| `Prospeccao` | `status` | `pendente`, `analisando`, `convertido`, `perdido` | `pendente` |
| `Diretoria` | `cargo` | `Presidente`, `Vice-Presidente`, `Diretor-Academico`, `Diretor-Financeiro`, `Diretor-Comercial`, `Diretor-Administrativo`, `Diretor-Tecnico` | — |

`entrada` soma como receita; `saida`, `despesa`, `infraestrutura` e `evento`
somam como despesa (`Financeiro.saidas`).

## 2. Validações

### Diretoria
- `nome` obrigatório, mínimo 3 caracteres.
- `ra` obrigatório e único.
- `curso` e `cargo` obrigatórios; cargo precisa estar no enum.
- Senha via bcrypt (`senha_hash`); nunca é serializada.

### Colaborador
- `nome` obrigatório (mín. 3), `ra` único, `curso` obrigatório.
- `periodo` inteiro entre 1 e 10 (opcional).
- `horas_aacc` >= 0.
- `horas_disponiveis = 480 − horas_aacc`; `lotado?` quando >= 480.

### PrestadorServico
- `horas_alocadas` > 0.
- Só aloca em projeto `aprovado` ou `em_andamento`.
- A soma das horas de todas as alocações do colaborador (excluindo a própria
  no update) não pode passar de 480h.

### Projeto
- `titulo` obrigatório, mínimo 5 caracteres.
- `valor` > 0 quando informado.
- Status no enum; `data_criacao` padrão hoje.

### Contrato
- Status no enum; `valor` > 0 quando informado.
- `periodo_fim` não pode ser anterior a `periodo_inicio`.

### Cliente
- `razao_social` obrigatória (mín. 3), `cnpj` obrigatório, único e no formato
  `XX.XXX.XXX/XXXX-XX`; e-mail e telefone com formato validado quando
  informados.

### Financeiro
- `tipo` no enum, `valor` > 0, `data` e `descricao` obrigatórios.
- `projeto_id` opcional.

### Prospeccao
- `cliente` obrigatório; status no enum.
- `observacoes_ml` até 2000 caracteres.

## 3. Ciclo de vida do projeto

Transições permitidas (validadas no `ProjetosController`):

```
pendente ──aprovar──> aprovado ──iniciar──> em_andamento ──concluir──> concluido
    └──────reprovar──> reprovado
```

- Só `pendente` pode ser aprovado ou reprovado.
- Só `aprovado` pode ser iniciado (grava `data_inicio`).
- Só `em_andamento` pode ser concluído (grava `data_fim`).
- Exclusão só para `pendente`, `reprovado` ou `cancelado`.
- `status` e `motivo_reprovacao` não podem ser alterados por `PUT` comum.
- Reprovação aceita um motivo opcional, guardado em `motivo_reprovacao`.

## 4. Alocação de horas (regra das 480h)

- Limite por colaborador: **480 horas** somando todas as alocações.
- A validação desconta a própria alocação no update (evita contar duas vezes).
- `colaboradores.horas_aacc` é o total alocado; os seeds o mantêm espelhado.
- A coluna antiga `horas_disponiveis` foi removida porque era sempre 0 e
  sombreava o método de mesmo nome.

## 5. Autorização (resumo)

Detalhes em [`03-use-cases.md`](03-use-cases.md) e
[`04-arquitetura.md`](04-arquitetura.md).

- Presidência (Presidente/Vice): tudo.
- Comercial/Técnico: projetos, contratos, projeções de prospecção.
- Financeiro/Administrativo: financeiro; Administrativo também cadastra pessoas.
- Acadêmico: cadastro de colaboradores.
- Toda conta autenticada consulta listas, painel, gráficos e edita o próprio perfil.

## 6. Dinheiro e datas no JSON

- `BigDecimal` é serializado como string pelo Rails; os controllers convertem
  valores monetários para `float` (`to_f`) antes de responder, porque o Qt lê
  números com `toDouble()`.
- Datas trafegam em ISO 8601 (`YYYY-MM-DD`); o Qt exibe `dd/MM/yyyy`.

## 7. Busca textual

`BuscaTextual#busca_textual(termo, *colunas)`:

- `LOWER(coluna) LIKE '%termo%' ESCAPE '\'` em qualquer banco.
- `%` e `_` digitados pelo usuário são escapados (não viram curinga).
- Acentuação não é normalizada (“prospeccao” não encontra “prospecção”).

## 8. Serviço Rust

### Classificação de prospecção
- Cada área da EJ tem uma lista de palavras-chave.
- A comparação é por palavra/frase inteira (evita “mata” em “tomate”).
- Texto é normalizado (minúsculas, pontuação → espaço) e stopwords PT-BR são
  ignoradas na contagem de frequência.
- A “confiança” é uma heurística de cobertura (texto + diversidade de áreas),
  **não** um modelo de ML.
- As palavras-chave são normalizadas uma única vez por processo (`OnceLock`).

### Rastreamento de notícias
- Consulta RSS público do Google Notícias e, se falhar, do Bing Notícias.
- Máximo de 10 manchetes, com data (`YYYY-MM-DD`) quando disponível.
- Fonte respondeu sem resultados → lista vazia (não é erro).
- Sem nenhuma fonte acessível → erro; o Rails devolve `503`.

### Gráficos
- O painel Qt consome `GET /api/v1/graficos` do Rails. As agregações simples
  usam SQL (`group/count/sum`); as séries temporais e as que tratam nulos
  (categoria, prazo, mês de criação) são montadas em Ruby para não depender de
  funções de data do SQLite.
- Financeiro mensal: últimos 12 meses; `entradas` = tipo `entrada`; `saidas` =
  todos os demais tipos; `saldo = entradas - saidas`; `acumulado` é a soma
  corrente reiniciada no primeiro mês da janela.
- Projetos por prazo: considera somente projetos `pendente`, `aprovado` ou
  `em_andamento`; sem `prazo` entra em "Sem prazo"; prazo anterior a hoje em
  "Atrasado".
- Horas: limite global de 480h por colaborador; `disponivel` nunca é negativo.
- Taxa de conversão: `prospecções em convertido / total de prospecções`.
- Ocupação: `horas alocadas / (colaboradores ativos × 480)`.
- O `GraficoService` em Rust (gRPC) também lê o SQLite em modo somente leitura
  e cobre financeiro por projeto/período e projetos por status/ano; ainda não
  é usado pelo painel.

### Inteligência de clientes e equipes (ML/DL)
- **Features da prospecção (8)**: aderência de área (máx. score de área / 4),
  volume de informações (tokens únicos / 50), potencial financeiro do cliente
  (`ln(1 + valor)` normalizado por `ln(1 + 100000)`), histórico de projetos
  (/5), estágio no funil (`convertido=1`, `analisando=0.65`, `pendente=0.45`,
  `perdido=0`), recência da captação (decaimento linear em 180 dias), capacidade
  da equipe (horas livres / capacidade) e conversão histórica do cliente.
- **Rede neural**: MLP 8 entradas → 8 neurônios ocultos (tanh) → 1 saída
  sigmoide. Pesos iniciais (priors): `[1.6, 0.6, 0.7, 0.5, 1.2, 0.6, 0.5, 0.6]`
  e viés `-2.2`. Quando há ao menos 4 prospecções rotuladas (`convertido` ou
  `perdido`) com as duas classes presentes, treina por backpropagation/SGD
  (400 épocas, taxa 0.05, L2 0.0001); a acurácia exibida é a de treino.
  Sem rótulos suficientes, o modelo opera em modo `priors`.
- **Potencial do cliente**: maior valor entre a predição do cliente (estágio
  `0.7` se tem projeto ativo, senão `0.4`; recência neutra `0.5`) e a
  probabilidade de suas prospecções.
- **Cruzamento cliente × aluno**: somente alunos ativos com
  `horas_disponiveis = max(480 - horas_aacc, 0) > 0`. Similaridade de áreas
  por cosseno de vetores de 4 áreas (curso, skills, áreas de interesse e
  histórico de projetos); similaridade de skills por cosseno de tokens.
  Score = `0,55*área + 0,25*skills + 0,12*disponibilidade + 0,08*experiência`
  (se não houver área identificada, troca os pesos de área e skills).
  Disponibilidade normalizada por 240h; experiência = projetos alocados / 3.
  Recomendam-se os 3 melhores alunos; em projetos, alunos já alocados são
  excluídos.
- **Prestações**: `por_area` conta projetos/horas/alunos por área de atuação;
  `horas_por_curso` soma `horas_alocadas` por curso do colaborador.

## 9. Limitações conhecidas

- A busca não ignora acentos.
- Não há endpoint de transição para o status `cancelado` de projeto.
- Contrato e prospecção têm status editável sem máquina de estados dedicada
  (apenas validação do enum).
- O AppImage depende da glibc e das bibliotecas gráficas do sistema.
- Extensões nativas das gems usam OpenSSL/libyaml/SQLite do sistema.
- A suíte de testes automatizados do Rails ainda está vazia; Rust tem 13
  testes unitários.
