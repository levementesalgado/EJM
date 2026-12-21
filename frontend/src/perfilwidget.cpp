#include "perfilwidget.h"
#include "formatutils.h"
#include "permissoes.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFrame>
#include <QJsonValue>

PerfilWidget::PerfilWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();

    connect(apiClient, &ApiClient::perfilReceived, this, &PerfilWidget::onPerfilRecebido);
    connect(apiClient, &ApiClient::perfilAtualizado, this, &PerfilWidget::onPerfilAtualizado);
}

void PerfilWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Meu Perfil");
    title->setStyleSheet("font-size: 20px; font-weight: 700; color: #0F172A;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    // Cabeçalho com a identidade da conta logada.
    QWidget *cabecalho = new QWidget;
    cabecalho->setObjectName("perfilCabecalho");
    cabecalho->setStyleSheet("QWidget#perfilCabecalho { background: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 10px; }");
    QHBoxLayout *cabecalhoLayout = new QHBoxLayout(cabecalho);
    cabecalhoLayout->setContentsMargins(10, 8, 10, 8);

    cabecalhoNome = new QLabel("--");
    cabecalhoNome->setStyleSheet("font-size: 16px; font-weight: 700; color: #0F172A; border: none; background: transparent;");
    cabecalhoLayout->addWidget(cabecalhoNome);

    cabecalhoDetalhe = new QLabel;
    cabecalhoDetalhe->setStyleSheet("font-size: 11px; color: #64748B; border: none; background: transparent;");
    cabecalhoLayout->addWidget(cabecalhoDetalhe);
    cabecalhoLayout->addStretch();
    mainLayout->addWidget(cabecalho);

    QHBoxLayout *colunas = new QHBoxLayout;

    // --- Dados da conta ---
    QGroupBox *dadosGroup = new QGroupBox("Dados da conta");
    QFormLayout *dadosLayout = new QFormLayout(dadosGroup);

    nomeInput = new QLineEdit;
    cursoInput = new QLineEdit;
    idadeInput = new QSpinBox;
    idadeInput->setRange(0, 99);
    idadeInput->setSpecialValueText("não informado");
    disponibilidadeInput = new QLineEdit;
    disponibilidadeInput->setPlaceholderText("Ex.: 20h/semana");

    dadosLayout->addRow("Nome:", nomeInput);
    dadosLayout->addRow("Curso:", cursoInput);
    dadosLayout->addRow("Idade:", idadeInput);
    dadosLayout->addRow("Disponibilidade:", disponibilidadeInput);

    salvarBtn = new QPushButton("Salvar alterações");
    connect(salvarBtn, &QPushButton::clicked, this, &PerfilWidget::onSalvarDados);
    dadosLayout->addRow(salvarBtn);

    // --- Senha ---
    QGroupBox *senhaGroup = new QGroupBox("Alterar senha");
    QFormLayout *senhaLayout = new QFormLayout(senhaGroup);

    senhaInput = new QLineEdit;
    senhaInput->setEchoMode(QLineEdit::Password);
    senhaInput->setPlaceholderText("mínimo 6 caracteres");
    confirmarInput = new QLineEdit;
    confirmarInput->setEchoMode(QLineEdit::Password);

    senhaBtn = new QPushButton("Trocar senha");
    connect(senhaBtn, &QPushButton::clicked, this, &PerfilWidget::onTrocarSenha);

    senhaLayout->addRow("Nova senha:", senhaInput);
    senhaLayout->addRow("Confirmar:", confirmarInput);
    senhaLayout->addRow(senhaBtn);

    // --- Permissões ---
    QGroupBox *permissoesGroup = new QGroupBox("Permissões do cargo");
    QVBoxLayout *permissoesLayout = new QVBoxLayout(permissoesGroup);
    permissoesLabel = new QLabel("--");
    permissoesLabel->setWordWrap(true);
    permissoesLabel->setTextFormat(Qt::RichText);
    permissoesLayout->addWidget(permissoesLabel);
    permissoesLayout->addStretch();

    colunas->addWidget(dadosGroup, 2);
    colunas->addWidget(senhaGroup, 2);
    colunas->addWidget(permissoesGroup, 3);

    mainLayout->addLayout(colunas);
    mainLayout->addStretch();
}

void PerfilWidget::setUsuario(const QJsonObject &user)
{
    usuario = user;
    preencher(user);
}

void PerfilWidget::refresh()
{
    // Recarrega do servidor: o usuário pode ter sido alterado em outra sessão.
    apiClient->getPerfil();
}

void PerfilWidget::preencher(const QJsonObject &user)
{
    usuario = user;

    cabecalhoNome->setText(user["nome"].toString());
    cabecalhoDetalhe->setText(QString("  •  %1  •  RA %2  •  %3")
                                 .arg(user["cargo"].toString(),
                                      user["ra"].toString(),
                                      user["curso"].toString()));

    nomeInput->setText(user["nome"].toString());
    cursoInput->setText(user["curso"].toString());
    idadeInput->setValue(user["idade"].toInt());
    disponibilidadeInput->setText(user["disponibilidade"].toString());

    atualizarPermissoes(user["cargo"].toString());
}

void PerfilWidget::atualizarPermissoes(const QString &cargo)
{
    QStringList itens;
    auto adicionar = [&itens](bool tem, const QString &texto) {
        itens << QString("%1 %2").arg(tem ? "✅" : "❌", texto);
    };

    adicionar(Permissoes::gerenciarProjetos(cargo), "Gerenciar projetos e contratos");
    adicionar(Permissoes::gerenciarFinanceiro(cargo), "Lançar e editar movimentações financeiras");
    adicionar(Permissoes::cadastrarPessoas(cargo), "Cadastrar colaboradores");
    adicionar(Permissoes::administrar(cargo), "Administrar diretoria e excluir registros");

    permissoesLabel->setText(
        QString("<b>%1</b><br><br>%2<br><br>"
                "<span style='color:#666'>As permissões são validadas pelo servidor; "
                "a tela apenas reflete o resultado.</span>")
            .arg(cargo.toHtmlEscaped(), itens.join("<br>")));
}

void PerfilWidget::onSalvarDados()
{
    if (nomeInput->text().trimmed().size() < 3) {
        QMessageBox::warning(this, "Nome inválido", "O nome precisa ter pelo menos 3 caracteres.");
        return;
    }

    salvarBtn->setEnabled(false);

    QJsonObject dados;
    dados["nome"] = nomeInput->text().trimmed();
    dados["curso"] = cursoInput->text().trimmed();
    dados["idade"] = idadeInput->value();
    dados["disponibilidade"] = disponibilidadeInput->text().trimmed();
    apiClient->atualizarPerfil(dados);
}

void PerfilWidget::onTrocarSenha()
{
    const QString senha = senhaInput->text();

    if (senha.size() < 6) {
        QMessageBox::warning(this, "Senha inválida", "A senha precisa ter pelo menos 6 caracteres.");
        return;
    }

    if (senha != confirmarInput->text()) {
        QMessageBox::warning(this, "Senhas diferentes", "A confirmação não confere com a nova senha.");
        return;
    }

    senhaBtn->setEnabled(false);

    QJsonObject dados;
    dados["senha"] = senha;
    apiClient->atualizarPerfil(dados);
}

void PerfilWidget::onPerfilRecebido(const QJsonObject &data)
{
    preencher(data);
}

void PerfilWidget::onPerfilAtualizado(const QJsonObject &data)
{
    preencher(data);

    salvarBtn->setEnabled(true);
    senhaBtn->setEnabled(true);
    senhaInput->clear();
    confirmarInput->clear();

    QMessageBox::information(this, "Perfil", "Dados atualizados com sucesso.");
}
