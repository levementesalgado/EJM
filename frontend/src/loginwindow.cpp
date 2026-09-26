#include "loginwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFrame>
#include <QLabel>

LoginWindow::LoginWindow(QWidget *parent)
    : QDialog(parent)
    , apiClient(new ApiClient(this))
{
    setupUI();
    setWindowTitle("EJM - Acesso ao Sistema");
    setFixedSize(320, 260);
    setStyleSheet(R"(
        QDialog {
            background: #C0C0C0;
            font-family: Tahoma, Arial, sans-serif;
            font-size: 11px;
        }
        QLabel {
            font-size: 11px;
            color: #000000;
        }
        QLineEdit {
            background: white;
            border: 2px inset #DFDFDF;
            padding: 3px;
            font-size: 11px;
            font-family: Tahoma;
        }
        QPushButton {
            background: #C0C0C0;
            border: 2px outset #DFDFDF;
            padding: 4px 12px;
            font-size: 11px;
            font-family: Tahoma;
            min-height: 22px;
        }
        QPushButton:pressed {
            border: 2px inset #DFDFDF;
        }
    )");

    connect(apiClient, &ApiClient::loginResponse, this, [this](const QJsonObject &response, bool success) {
        if (success) {
            authToken = response["token"].toString();
            userInfo = response["diretor"].toObject();
            emit loginSuccess(authToken);
            accept();
        } else {
            QMessageBox::warning(this, "Erro de Login", response["error"].toString());
            loginButton->setEnabled(true);
            loginButton->setText("Entrar");
        }
    });
}

LoginWindow::~LoginWindow() {}

QJsonObject LoginWindow::getUserInfo() const { return userInfo; }
QString LoginWindow::getAuthToken() const { return authToken; }

void LoginWindow::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(6);

    QLabel *titleLabel = new QLabel("EJM");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #000080; padding: 4px; font-family: Tahoma;");
    mainLayout->addWidget(titleLabel);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QLabel *subtitleLabel = new QLabel("Sistema de Gestão - Empresa Júnior");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("font-size: 10px; color: #808080; margin-bottom: 8px; font-family: Tahoma;");
    mainLayout->addWidget(subtitleLabel);

    QLabel *raLabel = new QLabel("Registro Acadêmico (RA):");
    raLabel->setStyleSheet("font-weight: bold; font-size: 11px;");
    mainLayout->addWidget(raLabel);

    raInput = new QLineEdit;
    raInput->setPlaceholderText("Ex: 2024001");
    mainLayout->addWidget(raInput);

    QLabel *senhaLabel = new QLabel("Senha:");
    senhaLabel->setStyleSheet("font-weight: bold; font-size: 11px;");
    mainLayout->addWidget(senhaLabel);

    senhaInput = new QLineEdit;
    senhaInput->setEchoMode(QLineEdit::Password);
    senhaInput->setPlaceholderText("Digite sua senha");
    mainLayout->addWidget(senhaInput);

    mainLayout->addSpacing(8);

    QHBoxLayout *btnLayout = new QHBoxLayout;
    btnLayout->addStretch();

    loginButton = new QPushButton("Entrar");
    loginButton->setFixedWidth(100);
    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::attemptLogin);
    btnLayout->addWidget(loginButton);

    QPushButton *cancelBtn = new QPushButton("Cancelar");
    cancelBtn->setFixedWidth(100);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(cancelBtn);

    mainLayout->addLayout(btnLayout);

    connect(senhaInput, &QLineEdit::returnPressed, this, &LoginWindow::attemptLogin);
}

void LoginWindow::attemptLogin()
{
    QString ra = raInput->text().trimmed();
    QString senha = senhaInput->text();

    if (ra.isEmpty() || senha.isEmpty()) {
        QMessageBox::warning(this, "Erro", "Preencha todos os campos.");
        return;
    }

    loginButton->setEnabled(false);
    loginButton->setText("Aguarde...");
    apiClient->login(ra, senha);
}
