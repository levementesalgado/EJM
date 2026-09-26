# EJM - Sistema de Gestão para Empresa Júnior

## Stack Definida
- **Backend:** Ruby on Rails 7.2 API Only (regra de negócio simples)
- **Tarefas pesadas:** Rust (ML, cálculos, geração de dados para gráficos)
- **Frontend:** Qt 5 C++ desktop (Fusion style, Qt Charts para gráficos)
- **Banco:** SQLite (desenvolvimento e AppImage portável)
- **Comunicação:** gRPC (Rails orquestra, Rust executa tarefas pesadas)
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

## Credenciais de Teste
- RA 2024001-2024005 / Senha 123456 (Diretoria)
- RA 2025001-2025010 (Colaboradores)
