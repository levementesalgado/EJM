# EJM - Sistema de Gestão para Empresa Júnior

## Stack Definida
- **Backend:** Ruby on Rails 7.2 API Only (regra de negócio simples)
- **Tarefas pesadas:** Rust (ML, cálculos, geração de dados para gráficos)
- **Frontend:** Qt 5 C++ desktop (Fusion style, Qt Charts para gráficos)
- **Banco:** SQLite (desenvolvimento e AppImage portável)
- **Comunicação:** REST entre Qt e Rails; gRPC Rails↔Rust ainda não integrado
  (o serviço Rust sobe sozinho e é testado via `cargo test`)
- **Auth:** JWT + bcrypt manual (coluna `senha_hash`, não `has_secure_password`)
- **Deploy:** AppImage único com frontend, backend, Qt 5 e Ruby embutidos, sem deploy cloud
- **Versionamento:** GitHub privado — github.com/levementesalgado/EJM

## Contexto
- Empresa Júnior da **Fatec de Capão Bonito - SP**
- 15 anos de documentação (contratos, registros)
- **23 sócios** da diretoria
- **Alunos da Fatec** são os prestadores de serviço
- Cursos: Silvicultura, Sistemas Inteligentes, Mecanização, Agroindústria, Gestão Empresarial

## Áreas de Atuação
1. Silvicultura
2. Sistemas Inteligentes
3. Agroindústria
4. Mecanização

## Entidades Detalhadas

### Diretoria
- **Campos:** nome, RA, curso, cargo na diretoria, idade, disponibilidade
- **Cargos:** Presidente, Vice-Presidente, Diretor-Academico, Diretor-Financeiro, Diretor-Comercial, Diretor-Administrativo, Diretor-Tecnico
- **Regra:** apenas 1 cargo por membro
- **Mandato:** variável (aberto)
- **RBAC:** `admin?` (Presidente/Vice), `pode_gerenciar_projetos?`, `pode_gerenciar_financeiro?`, `pode_cadastrar_pessoas?`

### Colaboradores
- Alunos Fatec interessados em participar
- Cadastrados pela diretoria
- **Campos:** nome, RA, curso, período, skills/competências, áreas de interesse, horas AACC
- **Regra:** pode estar em vários projetos, respeitando limite legal de horas de serviço

### Prestadores de Serviço
- Alunos Fatec **já alocados** em projetos (executam os serviços)
- Vínculo: colaborador ↔ projeto com horas alocadas, período

### Clientes
- Empresas da região de Capão Bonito
- **Campos:** razão social, CNPJ, telefone, email, endereço, contato responsável

### Projetos
- **Campos:** título, descrição, área(s) de atuação, cliente, valor, prazo, status, data início/fim, motivo reprovação
- **Status:** pendente → aprovado/em_andamento/reprovado/concluido/cancelado
- **Regra:** pode ser multidisciplinar (várias áreas)
- **Transições:** qualquer transição de status permitida via botões na UI

### Contratos
- **Regra:** sempre vinculado a um projeto específico
- **Campos:** valor, período, cláusulas, status, anexo

### Financeiro
- **Campos:** tipo (entrada/saída), valor, descrição, data, projeto, categoria, impostos, descontos
- **Dashboard:** entradas, saídas, saldo

### Prospecção
- **Campos:** cliente, tags, notícias, período contrato, status, data captação, observações ML
- **Status:** pendente → analisando → convertido/perdido
- **Fluxo:** ML analisa → diretoria converte em projeto

## Fluxos Críticos
1. **Aprovação de Projetos:** cliente solicita → diretoria analisa → aprova/reprova → aloca alunos
2. **Pesquisa de possíveis clientes (prospecção):** ML com documentos históricos, tags por cliente, tracker por nome de empresa, notícias atuais da área, períodos de contrato
3. **Registro de colaboradores:** diretoria cadastra alunos interessados

## Decisões de UI (v0.1.0)
- **Visual:** Windows XP / enterprise 2000 (Fusion style, palette fixa)
- **Gráficos:** Qt Charts (bar chart projetos, pie chart financeiro)
- **Sidebar:** botão selecionado fica azul `#316AC5`
- **Tabelas:** status somente leitura (editável via botões), outras colunas inline
- **Filtros:** client-side (status + busca textual)
- **QMessageBox:** estilo XP via `app.setStyleSheet`
- **GTK ignorado:** `QStyleFactory::create("Fusion")` + QPalette fixa

## AppImage
- Build: `APPIMAGE=1 ./scripts/build-appimage.sh` (monta o AppDir e chama `appimagetool`)
- Launcher (`ejm`): copia backend para `~/.local/share/ejm/backend/` (writable, workaround squashfs),
  sobe o Puma e só abre o frontend quando `/up` responde
- Estrutura: `AppRun → ejm` (launcher), `ejm-frontend` (binário Qt), `app/` (Rails + gems),
  `ruby/` (Ruby 3.4 com load-relative), `usr/lib` + `usr/plugins` (Qt 5.15 e dependências)
- Tamanho: ~450MB no disco (o AppImage comprimido fica bem menor)
- O launcher usa o runtime embutido quando existe e cai para o do sistema em desenvolvimento

## Inteligência de clientes e equipes (ML/DL)

### Rust (`rust-service/src/ml.rs`)
- Motor `--inteligencia`: lê o SQLite via `EJM_DB_PATH` (mesmo banco do Rails)
  e devolve JSON com modelo, resumo, prospecções, clientes, projetos,
  prestações (por área/curso) e alunos disponíveis.
- Rede neural MLP 8-8-1 (tanh na oculta, sigmoide na saída) com pesos priors;
  treina por backpropagation/SGD quando existem >= 4 prospecções rotuladas
  (`convertido`/`perdido`) das duas classes; caso contrário opera em `priors`.
- Cruzamento de perfis por similaridade de cosseno (áreas de atuação + tokens
  de curso/skills/áreas de interesse/histórico de projetos), ponderada com
  disponibilidade de horas (limite 480h) e experiência na EJ.
- 21 testes unitários (inclui treino da MLP, priors, recomendações, banco
  vazio e banco com rótulos das duas classes).

### Backend
- `GET /api/v1/inteligencia` (autenticado) chama `InteligenciaClientes`, que
  executa o binário Rust com `EJM_DB_PATH` apontando para o banco do
  ActiveRecord e timeout de 25s (processo em grupo é encerrado em timeout).
- Falha do binário/serviço responde `503` com mensagem explícita.

### Frontend
- Nova tela **Inteligência** na sidebar: 8 KPIs, banner do modelo e abas de
  Prospecções, Clientes, Projetos e prestações, Alunos disponíveis e resumo
  por área/curso. Selecionar uma linha exibe fatores do modelo e alunos
  recomendados com aderência e justificativa.

## Revisão v0.3.0 (telas, empacotamento e serviço Rust)

### Frontend
- Novas telas **Contratos**, **Financeiro** e **Diretoria**, com filtros,
  criação por diálogo e edição inline (`PUT`) dos campos simples.
- Financeiro mostra o resumo (entradas/saídas/saldo) e colore entradas/saídas.
- Botões e edições desabilitados conforme o cargo (contratos: projetos;
  financeiro: financeiro; diretoria: presidência).
- Prospecção ganhou **Rastrear notícias** (exibe as manchetes encontradas).

### Backend
- `GET/POST/PUT /api/v1/contratos` (global e aninhado em projetos), com
  `projeto_titulo` e `cliente` na resposta.
- `POST /api/v1/prospeccoes/:id/rastrear` grava as notícias e o período na
  prospecção; `RastrearNoticias` chama o binário Rust.
- Criação de diretoria aceita `senha` dentro de `diretoria`.
- Validação de período do contrato (fim >= início).
- `financeiro_json` inclui `projeto_titulo`.

### Rust
- `RastrearEmpresa` implementado com feeds RSS (parser próprio com
  `quick-xml`, URL encoding e datas RFC 822) + modo CLI `--rastrear NOME`.
- `GraficoService` implementado: agregações financeiras e de projetos lendo o
  SQLite do Rails (`rusqlite`, somente leitura, `EJM_DB_PATH`).
- 13 testes unitários cobrindo classificação, RSS, URL e agregações.

### Perfil da conta
- `GET /api/v1/auth/me` e `PUT /api/v1/auth/perfil` (nome, curso, idade,
  disponibilidade e senha da própria conta; cargo/RA não mudam por aqui).
- Tela **Meu Perfil** no Qt com cabeçalho da conta, formulário, troca de senha
  e lista de permissões do cargo.
- `POST /auth/criar_conta` deixou de ser público (qualquer um podia criar um
  Presidente); agora exige presidência.

### Gráficos
- `GET /api/v1/graficos`: 13 séries agregadas + resumo (ver seção
  "Painel de decisão" abaixo, que ampliou a versão inicial de 6 gráficos).
- Painel Qt com 16 gráficos em cards (linha, área, donuts, barras
  verticais/horizontais e barras empilhadas) em área rolável.

### Painel de decisão (v0.3.0)
- `GET /api/v1/graficos` ampliado para 13 séries + resumo (12 meses de
  financeiro/projetos, tipos, categorias, projetos por cliente/área/prazo,
  horas com disponibilidade, cursos, prospecções, contratos, KPIs de
  pipeline, ticket médio, ocupação e conversão).
- `DashboardWidget` reescrito: 8 KPIs, leitura executiva automática, 16
  gráficos Qt Charts (linha, área, donuts, barras verticais/horizontais,
  barras empilhadas) em cards com rolagem.
- Tema global moderno (QSS em `main.cpp`), sidebar escura com usuário logado,
  login redesenhado e títulos/tabelas das demais telas atualizados.
- Login com aviso inline ("RA ou senha inválidos" / "Preencha todos os
  campos.") no card, limpeza da senha e reabilitação do botão.
- Correção no `ApiClient`: erro 401 no login agora volta como
  `loginResponse(false)` e reabilita o botão (antes ficava em "Entrando...").
- Formatadores: `formatarMoeda` com milhar pt-BR e `formatarMoedaCompacta`.
- Dados do executável único: SQLite em `~/.local/share/ejm/ejm.sqlite3`
  (diretório sobrescrito por `EJM_DATA_DIR`); o `.run` reextrai o runtime
  quando o arquivo é regerado (stamp por tamanho/mtime), não só na 1ª execução.

### Otimizações
- SQLite com WAL, `synchronous=NORMAL`, `foreign_keys` e `busy_timeout`.
- Novos índices: `prospeccoes.status`, `contratos.status`,
  `financeiros(tipo, data)`.
- N+1 removido em clientes (includes projetos) e financeiros (includes
  projeto); contagens do dashboard em uma query `group(:status)`.
- Rust: palavras-chave normalizadas uma única vez por processo (`OnceLock`)
  em vez de a cada análise.

### Empacotamento
- `scripts/build-appimage.sh` agora embute Qt 5 (bibliotecas + plugins xcb) e
  Ruby 3.4 compilado com `--enable-load-relative` no AppDir.
- Novo modo `SELFEXTRACT=1`: gera `EJM-x86_64.run`, um único executável
  autoextraível (funciona sem appimagetool/FUSE).
- O launcher usa o runtime embutido quando presente e aponta as gems por
  symlink, sem duplicar ~150MB no primeiro run.

## Revisão v0.2.0 (dívidas técnicas)

### Backend
- **Busca:** `ILIKE` não existe no SQLite. Criado concern `BuscaTextual`
  (`LOWER(col) LIKE ? ESCAPE '\'`) usado em clientes, colaboradores e projetos.
- **JWT:** removido `ExceptionHandler::InvalidToken` (constante inexistente);
  erros de token agora são `JsonWebToken::DecodeError` → 401 com mensagem.
  Segredo pode vir de `EJM_JWT_SECRET`.
- **RBAC:** autorização centralizada em `before_action`s no
  `ApplicationController` (`require_admin!`, `require_gerenciar_projetos!`,
  `require_gerenciar_financeiro!`, `require_cadastrar_pessoas!`). Antes,
  `prestador_servicos` e as transições de projeto ficavam abertas.
- **Financeiro global:** `GET/POST /api/v1/financeiros` (o controller também
  atende `/projetos/:id/financeiros`). Antes só existia a rota aninhada.
- **`horas_disponiveis`:** coluna removida por migração; era sempre 0 e o
  método de mesmo nome a sombreava.
- **Horas de alocação:** validação de `PrestadorServico` não conta mais a
  própria alocação duas vezes no `update`.
- **`Financeiro#saldo`:** removido (método de instância somava a tabela toda).
- **Dinheiro no JSON:** `BigDecimal` vira string no Rails; somas e valores
  monetários são convertidos para `float` para o Qt (`toDouble`) funcionar.
- **Seeds:** agora criam contratos, alocações e prospecções (antes as telas
  abriam vazias) e há despesas sem projeto.

### Frontend
- Filtros de clientes/colaboradores conectados (antes o campo existia e não
  filtrava); filtro de status de projetos compara o código
  (`em_andamento`) e não o rótulo.
- Botão "Analisar" da prospecção renomeado para "(tags)" e o aviso de que o
  rastreamento de notícias não existe.
- Edição inline implementada de fato (PUT) nos campos simples; colunas
  calculadas são somente leitura.
- Formulários de novo cliente, colaborador e projeto (antes eram
  `QMessageBox` "será implementado").
- Reprovar projeto pede o motivo e envia `motivo`.
- Erros da API exibidos ao usuário (incluindo 403 do RBAC) e logout forçado
  em 401.
- URL da API via `EJM_API_URL`.

### Rust
- Removidas dependências não usadas (`sqlx`/PostgreSQL, `reqwest`) que
  contradiziam a decisão por SQLite e quebravam o build.
- `AnalisarDocumentos`/`GerarTags` classificam por área com palavras-chave
  (comparação por palavra/frase inteira, stopwords PT-BR) + 6 testes unitários.
- `RastrearEmpresa` retorna `nao_implementado` em vez de notícias fictícias;
  `GraficoService` retorna `UNIMPLEMENTED` (Rails agrega).
- Endereço configurável por `EJM_GRPC_ADDR`.

### Empacotamento
- Launcher do AppImage copia o backend para `~/.local/share/ejm/backend`
  (como documentado), refaz a cópia por versão, gera um segredo JWT local e
  espera `/up` antes de abrir o frontend (antes usava `sleep 2`).
- `AppRun` (symlink) e `VERSION` adicionados; `AppDir/app` e o binário do
  frontend deixaram de ser versionados (eram ~8 mil arquivos de gems).
- `scripts/build-appimage.sh` monta o AppDir e gera o AppImage.
- `config/master.key` removido do versionamento.
- **Produção local:** `config.force_ssl` só liga com `EJM_FORCE_SSL=true`
  (antes o Rails redirecionava `http://127.0.0.1` para `https` e o launcher
  nunca via `/up`). O launcher gera `SECRET_KEY_BASE` local, então roda em
  produção sem `master.key`.
- Correções achadas testando o launcher: `cp -a` de um `app` symlink copiava
  o link (agora copia o conteúdo); `RUBY_ABI` usava `3.4` em vez de `3.4.0`
  e reinstalava as gems; o PID usado para checar/encerrar o Puma era o do
  subshell (agora usa o `puma.pid`).

### Limitações conhecidas
- O AppImage embute Qt 5 e Ruby, mas não a glibc nem as bibliotecas gráficas
  do sistema (X11, OpenGL): a máquina precisa ser compatível com a glibc usada
  no build. Gere o AppImage em uma distribuição tão antiga quanto a mais antiga
  que você quer suportar.
- Extensões nativas das gems (OpenSSL, libyaml, SQLite) usam as bibliotecas do
  sistema; em distribuições antigas elas podem faltar.
- O rastreamento de notícias depende de feeds públicos e de rede; sem
  conexão a tela mostra o erro retornado.
- Acentos não são normalizados na busca.

## Credenciais de Teste
- RA 2024001-2024005 / Senha 123456 (Diretoria)
- RA 2025001-2025010 (Colaboradores)
