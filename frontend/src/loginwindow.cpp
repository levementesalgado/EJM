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
    setFixedSize(340, 300);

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
    mainLayout->setContentsMargins(24, 20, 24, 16);
    mainLayout->setSpacing(6);

    QLabel *titleLabel = new QLabel("EJM");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #2A56A5; font-family: Tahoma;");
    mainLayout->addWidget(titleLabel);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QLabel *subtitleLabel = new QLabel("Sistema de Gestão - Empresa Júnior");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("font-size: 10px; color: #666; font-family: Tahoma;");
    mainLayout->addWidget(subtitleLabel);

    mainLayout->addSpacing(8);

    QLabel *raLabel = new QLabel("Registro Acadêmico (RA):");
    raLabel->setStyleSheet("font-weight: bold; font-size: 11px; font-family: Tahoma; color: #000;");
    mainLayout->addWidget(raLabel);

    raInput = new QLineEdit;
    raInput->setPlaceholderText("Ex: 2024001");
    raInput->setStyleSheet("background: white; border: 1px solid #7F9DB9; padding: 4px; font-size: 11px; font-family: Tahoma; color: #000;");
    mainLayout->addWidget(raInput);

    QLabel *senhaLabel = new QLabel("Senha:");
    senhaLabel->setStyleSheet("font-weight: bold; font-size: 11px; font-family: Tahoma; color: #000;");
    mainLayout->addWidget(senhaLabel);

    senhaInput = new QLineEdit;
    senhaInput->setEchoMode(QLineEdit::Password);
    senhaInput->setPlaceholderText("Digite sua senha");
    senhaInput->setStyleSheet("background: white; border: 1px solid #7F9DB9; padding: 4px; font-size: 11px; font-family: Tahoma; color: #000;");
    mainLayout->addWidget(senhaInput);

    mainLayout->addSpacing(16);

    QHBoxLayout *btnLayout = new QHBoxLayout;
    btnLayout->addStretch();

    loginButton = new QPushButton("Entrar");
    loginButton->setFixedWidth(100);
    loginButton->setStyleSheet("QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #ECE9D8); border: 1px solid #ACA899; border-radius: 3px; padding: 4px 12px; font-size: 11px; font-family: Tahoma; min-height: 22px; color: #000; } QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #D6D2C2); border: 1px solid #316AC5; } QPushButton:pressed { background: #D6D2C2; border: 1px inset #ACA899; }");
    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::attemptLogin);
    btnLayout->addWidget(loginButton);

    QPushButton *cancelBtn = new QPushButton("Cancelar");
    cancelBtn->setFixedWidth(100);
    cancelBtn->setStyleSheet("QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #ECE9D8); border: 1px solid #ACA899; border-radius: 3px; padding: 4px 12px; font-size: 11px; font-family: Tahoma; min-height: 22px; color: #000; } QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #D6D2C2); border: 1px solid #316AC5; } QPushButton:pressed { background: #D6D2C2; border: 1px inset #ACA899; }");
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
