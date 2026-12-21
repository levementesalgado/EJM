# Diagrama de Casos de Uso — EJM

> Diagrama em **PlantUML** (renderize com `plantuml` ou `scripts/render-docs.sh`).

Atores reais: os sete cargos da diretoria. Não existem "Secretário" nem
"Admin" separados — a presidência acumula as permissões administrativas.

```plantuml
@startuml
left to right direction
skinparam packageStyle rectangle
skinparam nodesep 8
skinparam ranksep 20

actor "Qualquer conta autenticada" as AU
actor "Presidente" as P
actor "Vice-Presidente" as V
actor "Diretor-Comercial" as C
actor "Diretor-Tecnico" as T
actor "Diretor-Financeiro" as F
actor "Diretor-Administrativo" as A
actor "Diretor-Academico" as AC

rectangle "Sistema EJM" {
  usecase "Autenticar" as UC01
  usecase "Consultar painel e gráficos" as UC02
  usecase "Consultar projetos" as UC03
  usecase "Criar/editar projeto" as UC04
  usecase "Aprovar / reprovar projeto" as UC05
  usecase "Iniciar / concluir projeto" as UC06
  usecase "Alocar prestador" as UC07
  usecase "Excluir projeto" as UC08
  usecase "Consultar contratos" as UC09
  usecase "Criar/editar contrato" as UC10
  usecase "Consultar financeiro" as UC11
  usecase "Lançar/editar movimentação" as UC12
  usecase "Consultar colaboradores" as UC13
  usecase "Cadastrar/editar colaborador" as UC14
  usecase "Consultar diretoria" as UC15
  usecase "Cadastrar/excluir membro da diretoria" as UC16
  usecase "Editar o próprio perfil/senha" as UC17
  usecase "Gerenciar prospecção" as UC18
  usecase "Analisar tags" as UC19
  usecase "Rastrear notícias" as UC20
  usecase "Converter/perder prospecção" as UC21
  usecase "Excluir cliente/colaborador" as UC22
}

AU --> UC01
AU --> UC02
AU --> UC03
AU --> UC09
AU --> UC11
AU --> UC13
AU --> UC15
AU --> UC17

P --> UC04
P --> UC05
P --> UC06
P --> UC07
P --> UC08
P --> UC10
P --> UC12
P --> UC14
P --> UC16
P --> UC18
P --> UC19
P --> UC20
P --> UC21
P --> UC22

V --> UC04
V --> UC05
V --> UC06
V --> UC07
V --> UC08
V --> UC10
V --> UC12
V --> UC14
V --> UC16
V --> UC18
V --> UC19
V --> UC20
V --> UC21
V --> UC22

C --> UC04
C --> UC05
C --> UC06
C --> UC07
C --> UC08
C --> UC10
C --> UC18
C --> UC19
C --> UC20
C --> UC21

T --> UC04
T --> UC05
T --> UC06
T --> UC07
T --> UC08
T --> UC10
T --> UC18
T --> UC19
T --> UC20
T --> UC21

F --> UC12
A --> UC12
A --> UC14
AC --> UC14

UC04 --> UC05
UC05 --> UC06
UC19 --> UC20
UC20 --> UC21

@enduml
```

## Matriz de permissões

Fonte: `Diretoria#admin?/pode_*` no backend e `frontend/src/permissoes.h`.

| Cargo | Admin | Projetos e contratos | Financeiro | Pessoas |
|-------|:-----:|:--------------------:|:----------:|:-------:|
| Presidente | ✅ | ✅ | ✅ | ✅ |
| Vice-Presidente | ✅ | ✅ | ✅ | ✅ |
| Diretor-Comercial | — | ✅ | — | — |
| Diretor-Tecnico | — | ✅ | — | — |
| Diretor-Financeiro | — | — | ✅ | — |
| Diretor-Administrativo | — | — | ✅ | ✅ |
| Diretor-Academico | — | — | — | ✅ |

- **Admin** = presidência: cadastrar/excluir membros da diretoria, excluir
  clientes e colaboradores.
- **Projetos** = criar/editar projetos, aprovar/reprovar/iniciar/concluir,
  alocar prestadores, criar/editar contratos, gerenciar prospecções.
- **Financeiro** = criar/editar lançamentos (globais ou de projeto).
- **Pessoas** = cadastrar/editar colaboradores.
- Qualquer conta autenticada pode **consultar** listas, painel e gráficos e
  **editar o próprio perfil** (nome, curso, idade, disponibilidade e senha).

## Fluxos principais

### 1. Aprovação de projeto
```
Cliente solicita → diretoria comercial/técnica cria o projeto (pendente)
→ analisa → aprova ou reprova (com motivo) → inicia → conclui
```

### 2. Contrato
```
Projeto aprovado → cria contrato (rascunho) → ativa → finaliza ao encerrar
```

### 3. Prospecção
```
Cadastra cliente e prospecção → analisa tags (Rust)
→ rastreia notícias (Rust consulta RSS) → converte em cliente ativo ou perde
```

### 4. Alocação de colaboradores
```
Projeto aprovado/em andamento → escolhe colaborador com horas disponíveis
→ aloca (máximo 480h somando todas as alocações)
```

### 5. Controle financeiro
```
Lançamento (entrada/saída/despesa/infraestrutura/evento), com ou sem projeto
→ resumo de entradas, saídas e saldo → gráficos mensais no painel
```

### 6. Conta e perfil
```
Login (RA + senha) → JWT 24h → tela "Meu Perfil" mostra dados e permissões
→ usuário altera os próprios dados ou senha
```
