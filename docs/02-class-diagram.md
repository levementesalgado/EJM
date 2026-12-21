# Diagramas de Classes — EJM

Três visões: domínio do backend (Rails), serviço Rust e frontend Qt. Métodos
mostrados são os que existem no código.

> Diagramas em **PlantUML** (renderize com `plantuml` ou `scripts/render-docs.sh`).

## 1. Domínio (Rails)

```plantuml
@startuml
skinparam classAttributeIconSize 0
hide circle

abstract class ApplicationRecord {
  + busca_textual(termo, colunas)
}

class Diretoria {
  + id : int
  + nome : string
  + ra : string
  + curso : string
  + cargo : string
  + idade : int
  + disponibilidade : string
  + mandato_inicio : date
  + mandato_fim : date
  + senha_hash : string
  + setSenha(plain)
  + authenticate(plain) : Diretoria
  + admin?() : bool
  + pode_gerenciar_projetos?() : bool
  + pode_gerenciar_financeiro?() : bool
  + pode_cadastrar_pessoas?() : bool
  + to_json_safe() : Hash
}

class Cliente {
  + id : int
  + razao_social : string
  + cnpj : string
  + telefone : string
  + email : string
  + endereco : text
  + contato_responsavel : string
  + projetos_ativos() : Projeto
  + total_projetos() : int
}

class Projeto {
  + id : int
  + titulo : string
  + descricao : text
  + cliente_id : int
  + diretoria_id : int
  + valor : decimal
  + prazo : date
  + status : string
  + data_criacao : date
  + data_inicio : date
  + data_fim : date
  + motivo_reprovacao : text
  + pode_aprovar?() : bool
  + pode_iniciar?() : bool
  + pode_concluir?() : bool
  + colaboradores_alocados() : string[]
  + total_horas() : int
}

class Contrato {
  + id : int
  + projeto_id : int
  + valor : decimal
  + periodo_inicio : date
  + periodo_fim : date
  + clausulas : text
  + status : string
  + anexo_path : string
  + ativos() : Contrato
}

class Financeiro {
  + id : int
  + projeto_id : int
  + tipo : string
  + valor : decimal
  + descricao : text
  + data : date
  + categoria : string
  + impostos : string
  + descontos : string
  + entradas() : Financeiro
  + saidas() : Financeiro
  + por_periodo(inicio, fim) : Financeiro
  + por_tipo(tipo) : Financeiro
  + recentes() : Financeiro
  + lucro?() : bool
}

class Colaborador {
  + id : int
  + nome : string
  + ra : string
  + curso : string
  + periodo : string
  + skills : text
  + areas_interesse : text
  + horas_aacc : int
  + ativo : bool
  + ativos() : Colaborador
  + disponiveis() : Colaborador
  + horas_disponiveis() : int
  + horas_restantes() : int
  + lotado?() : bool
}

class PrestadorServico {
  + id : int
  + colaborador_id : int
  + projeto_id : int
  + horas_alocadas : int
  + data_inicio : date
  + data_fim : date
  + por_projeto(id) : PrestadorServico
  + por_colaborador(id) : PrestadorServico
  - colaborador_nao_lotado()
  - projeto_ativo()
}

class AreaAtuacao {
  + id : int
  + nome : string
  + descricao : text
}

class ProjetoArea {
  + id : int
  + projeto_id : int
  + area_atuacao_id : int
}

class Prospeccao {
  + id : int
  + cliente_id : int
  + tags : text
  + noticias : text
  + periodo_contrato : string
  + status : string
  + data_captacao : date
  + observacoes_ml : text
  + pendentes() : Prospeccao
  + ativas() : Prospeccao
  + pode_analisar?() : bool
  + converter!()
  + perder!()
}

ApplicationRecord <|-- Diretoria
ApplicationRecord <|-- Cliente
ApplicationRecord <|-- Projeto
ApplicationRecord <|-- Contrato
ApplicationRecord <|-- Financeiro
ApplicationRecord <|-- Colaborador
ApplicationRecord <|-- PrestadorServico
ApplicationRecord <|-- AreaAtuacao
ApplicationRecord <|-- ProjetoArea
ApplicationRecord <|-- Prospeccao

Diretoria "1" --> "*" Projeto : orienta
Cliente "1" --> "*" Projeto : solicita
Cliente "1" --> "*" Prospeccao : rastreia
Projeto "1" --> "0..1" Contrato : possui
Projeto "1" --> "*" Financeiro : gera
Projeto "1" --> "*" PrestadorServico : aloca
Colaborador "1" --> "*" PrestadorServico : executa
Projeto "1" --> "*" ProjetoArea
AreaAtuacao "1" --> "*" ProjetoArea

@enduml
```

## 2. Serviços do backend

```plantuml
@startuml
skinparam classAttributeIconSize 0
hide circle

class JsonWebToken {
  + ALGORITHM : string
  + EXPIRACAO_PADRAO : Duration
  + encode(payload, exp) : string
  + decode(token) : HashWithIndifferentAccess
  - secret() : string
}

class DecodeError <<exception>>

class BuscaTextual <<concern>> {
  + busca_textual(termo, colunas)
}

class RastrearNoticias {
  + para(empresa) : Resultado
  + executar() : Resultado
  - binario() : string
  - executar_binario(bin)
  - falha(mensagem) : Resultado
}

class Resultado <<struct>> {
  + noticias : string[]
  + periodo_contrato : string
  + status : string
  + erro : string
}

abstract class ApplicationController {
  - authenticate_request()
  + require_admin!()
  + require_gerenciar_projetos!()
  + require_gerenciar_financeiro!()
  + require_cadastrar_pessoas!()
  + current_diretor() : Diretoria
}

JsonWebToken ..> DecodeError : levanta
RastrearNoticias --> Resultado : retorna
ApplicationController ..> JsonWebToken : usa
ApplicationRecord ..> BuscaTextual : inclui

@enduml
```

## 3. Serviço Rust

```plantuml
@startuml
skinparam classAttributeIconSize 0
hide circle

interface ProspeccaoService {
  + analisar_documentos(req) : AnalisarResponse
  + rastrear_empresa(req) : RastrearResponse
  + gerar_tags(req) : TagsResponse
}

interface GraficoService {
  + gerar_dados_financeiros(req) : DadosFinanceirosResponse
  + gerar_dados_projetos(req) : DadosProjetosResponse
}

class ProspeccaoServiceImpl {
  + analisar_documentos(req) : AnalisarResponse
  + rastrear_empresa(req) : RastrearResponse
  + gerar_tags(req) : TagsResponse
}

class GraficoServiceImpl {
  + gerar_dados_financeiros(req) : DadosFinanceirosResponse
  + gerar_dados_projetos(req) : DadosProjetosResponse
}

class AreaTermos {
  + area : str
  + termos : Vec<String>
}

class Funcoes <<free functions>> {
  + normalizar(texto) : String
  + tokens(texto) : Vec<String>
  + pontuar_areas(texto) : HashMap
  + palavras_frequentes(texto, limite) : Vec<String>
  + confianca(palavras, areas) : f64
  + tabela_termos() : AreaTermos
  + buscar_noticias(empresa) : [noticias, periodo]
  + parse_rss(xml) : Vec<Item>
  + formatar_data(rfc822) : String
  + url_encode(texto) : String
  + abrir_banco() : Connection
  + dados_financeiros(conn, req) : DadosFinanceirosResponse
  + dados_projetos(conn, req) : DadosProjetosResponse
  + executar_cli(args) : bool
}

ProspeccaoService <|.. ProspeccaoServiceImpl
GraficoService <|.. GraficoServiceImpl
ProspeccaoServiceImpl ..> Funcoes
GraficoServiceImpl ..> Funcoes
Funcoes ..> AreaTermos : cache OnceLock

@enduml
```

## 4. Frontend Qt

```plantuml
@startuml
skinparam classAttributeIconSize 0
hide circle

class ApiClient {
  + tipo : RequestType
  + setBaseUrl(url)
  + setAuthToken(token)
  + login(ra, senha)
  + getDashboard()
  + getGraficos()
  + getPerfil()
  + atualizarPerfil(dados)
  + getProjetos()
  + getContratos()
  + getFinanceiros()
  + getDiretorias()
  + getProspeccoes()
  + criarProjeto(dados)
  + criarContrato(dados)
  + criarFinanceiro(dados)
  + criarDiretoria(dados)
  + aprovarProjeto(id)
  + reprovarProjeto(id, motivo)
  + analisarProspeccao(id)
  + rastrearNoticias(id)
  + atualizarRegistro(caminho, dados)
  - handleReply(reply)
  - mensagemDeErro(reply, doc) : QString
}

class MainWindow {
  + MainWindow(token, user)
  + aplicarPermissoes(user)
  + selectButton(index)
  + showDashboard()
  + showProjetos()
  + showContratos()
  + showFinanceiros()
  + showDiretoria()
  + showPerfil()
  + logout()
  - usuarioAtual : QJsonObject
}

class LoginWindow {
  + getUserInfo() : QJsonObject
  + getAuthToken() : QString
  + attemptLogin()
}

abstract class WidgetBase <<QWidget>>

ApiClient <.. WidgetBase : recebe no construtor

WidgetBase <|-- DashboardWidget
WidgetBase <|-- ProjetosWidget
WidgetBase <|-- ClientesWidget
WidgetBase <|-- ColaboradoresWidget
WidgetBase <|-- ProspeccaoWidget
WidgetBase <|-- ContratosWidget
WidgetBase <|-- FinanceirosWidget
WidgetBase <|-- DiretoriaWidget
WidgetBase <|-- PerfilWidget

MainWindow --> ApiClient : usa
MainWindow --> LoginWindow : recebe token/user
MainWindow *-- DashboardWidget
MainWindow *-- ProjetosWidget
MainWindow *-- ContratosWidget
MainWindow *-- FinanceirosWidget
MainWindow *-- DiretoriaWidget
MainWindow *-- PerfilWidget

@enduml
```

## 5. Máquinas de estado

### Projeto

```plantuml
@startuml
[*] --> pendente : criar
pendente --> aprovado : aprovar (comercial/técnica/presidência)
pendente --> reprovado : reprovar (motivo opcional)
aprovado --> em_andamento : iniciar (registra data_inicio)
em_andamento --> concluido : concluir (registra data_fim)
pendente --> [*] : excluir
reprovado --> [*] : excluir
cancelado --> [*] : excluir

note right of pendente
  Transições validadas no controller
  (pode_aprovar?/pode_iniciar?/pode_concluir?).
  "cancelado" existe no enum, mas não
  há endpoint de transição.
end note
@enduml
```

### Contrato

```plantuml
@startuml
[*] --> rascunho : criar (default)
rascunho --> ativo
rascunho --> cancelado
ativo --> finalizado
ativo --> cancelado
finalizado --> [*]
cancelado --> [*]

note right of rascunho
  Status é campo editável (enum validado),
  sem endpoints de transição dedicados.
end note
@enduml
```

### Prospecção

```plantuml
@startuml
[*] --> pendente : criar (default)
pendente --> analisando : analisar (se pode_analisar?)
analisando --> analisando : rastrear notícias (não muda status)
pendente --> convertido : converter
analisando --> convertido : converter
pendente --> perdido : perder
analisando --> perdido : perder
convertido --> [*]
perdido --> [*]
@enduml
```

## Responsabilidades

| Camada | Classe | Responsabilidade |
|--------|--------|------------------|
| Domínio | `Diretoria` | Autenticação (bcrypt), RBAC e mandato |
| Domínio | `Projeto` | Ciclo de vida e horas alocadas |
| Domínio | `PrestadorServico` | Alocação com limite global de 480h |
| Domínio | `Contrato` | Período, cláusulas e status do contrato |
| Domínio | `Financeiro` | Lançamentos por projeto ou gerais |
| Domínio | `Colaborador` | Disponibilidade e horas AACC |
| Domínio | `Prospeccao` | Estado da oportunidade e notícias |
| Serviço | `JsonWebToken` | Emissão/validação do JWT HS256 |
| Serviço | `BuscaTextual` | `LIKE`/`LOWER` portátil com escape |
| Serviço | `RastrearNoticias` | Ponte Rails → CLI Rust |
| Rust | `ProspeccaoServiceImpl` | Tags, análise e notícias |
| Rust | `GraficoServiceImpl` | Agregações sobre o SQLite |
| Qt | `ApiClient` | Toda a comunicação HTTP |
| Qt | `MainWindow` | Composição das telas e RBAC visual |
