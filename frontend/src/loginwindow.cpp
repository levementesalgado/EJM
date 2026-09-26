#include "loginwindow.h"
#include <QVBoxLayout>
#include <QMessageBox>

LoginWindow::LoginWindow(QWidget *parent)
    : QDialog(parent)
    , apiClient(new ApiClient(this))
{
    setupUI();
    setWindowTitle("EJM - Login");
    setFixedSize(350, 280);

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

    QLabel *titleLabel = new QLabel("EJM");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 32px; font-weight: bold; color: #2c3e50; margin: 10px;");
    mainLayout->addWidget(titleLabel);

    QLabel *subtitleLabel = new QLabel("Sistema de Gestão - Empresa Júnior");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("font-size: 11px; color: #7f8c8d; margin-bottom: 15px;");
    mainLayout->addWidget(subtitleLabel);

    QLabel *raLabel = new QLabel("RA:");
    raLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(raLabel);

    raInput = new QLineEdit;
    raInput->setPlaceholderText("Digite seu RA");
    mainLayout->addWidget(raInput);

    QLabel *senhaLabel = new QLabel("Senha:");
    senhaLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(senhaLabel);

    senhaInput = new QLineEdit;
    senhaInput->setEchoMode(QLineEdit::Password);
    senhaInput->setPlaceholderText("Digite sua senha");
    mainLayout->addWidget(senhaInput);

    loginButton = new QPushButton("Entrar");
    loginButton->setStyleSheet("QPushButton { background: #3498db; color: white; padding: 10px; border-radius: 4px; font-weight: bold; font-size: 14px; } QPushButton:hover { background: #2980b9; }");
    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::attemptLogin);
    mainLayout->addWidget(loginButton);

    connect(senhaInput, &QLineEdit::returnPressed, this, &LoginWindow::attemptLogin);
}

void LoginWindow::attemptLogin()
{
    QString ra = raInput->text().trimmed();
    QString senha = senhaInput->text();

    if (ra.isEmpty() || senha.isEmpty()) {
        QMessageBox::warning(this, "Erro", "Preencha todos os campos");
        return;
    }

    loginButton->setEnabled(false);
    loginButton->setText("Entrando...");
    apiClient->login(ra, senha);
}
