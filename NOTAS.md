# EJM - Sistema de Gestão para Empresa Júnior

## Stack Definida
- **Backend:** Ruby on Rails 7.2 API Only (regra de negócio simples)
- **Tarefas pesadas:** Rust (ML, cálculos, geração de dados para gráficos)
- **Frontend:** Qt 5 C++ desktop (Fusion style, Qt Charts para gráficos)
- **Banco:** SQLite (desenvolvimento e AppImage portável)
- **Comunicação:** REST entre Qt e Rails; gRPC Rails↔Rust ainda não integrado
  (o serviço Rust sobe sozinho e é testado via `cargo test`)
- **Auth:** JWT + bcrypt manual (coluna `senha_hash`, não `has_secure_password`)
- **Deploy:** AppImage único (~50MB), sem deploy cloud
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
- Build: `appimagetool EJM-AppImage EJM-x86_64.AppImage`
- Launcher (`ejm`): copia backend para `~/.local/share/ejm/backend/` (writable, workaround squashfs)
- Estrutura: `AppRun → ejm` (launcher), `ejm-frontend` (binário Qt)
- Tamanho: ~50MB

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
- O AppImage não empacota o Qt 5 nem o Ruby: a máquina precisa tê-los.
- Rastreamento de notícias e o `GraficoService` continuam não implementados.
- Não há tela de contratos, financeiro nem diretoria no frontend.
- Acentos não são normalizados na busca.

## Credenciais de Teste
- RA 2024001-2024005 / Senha 123456 (Diretoria)
- RA 2025001-2025010 (Colaboradores)
