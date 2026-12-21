#include "loginwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QLabel>
#include <QFont>

LoginWindow::LoginWindow(QWidget *parent)
    : QDialog(parent)
    , apiClient(new ApiClient(this))
{
    setupUI();
    setWindowTitle("EJM — Acesso ao Sistema");
    setFixedSize(430, 560);

    connect(apiClient, &ApiClient::loginResponse, this, [this](const QJsonObject &response, bool success) {
        if (success) {
            authToken = response["token"].toString();
            userInfo = response["diretor"].toObject();
            emit loginSuccess(authToken);
            accept();
        } else {
            const QString erro = response["error"].toString().trimmed();
            erroLabel->setText(erro.isEmpty() ? "RA ou senha inválidos." : erro);
            erroLabel->setVisible(true);
            loginButton->setEnabled(true);
            loginButton->setText("Entrar");
            senhaInput->clear();
            senhaInput->setFocus();
        }
    });
}

LoginWindow::~LoginWindow() {}

QJsonObject LoginWindow::getUserInfo() const { return userInfo; }
QString LoginWindow::getAuthToken() const { return authToken; }

void LoginWindow::setupUI()
{
    setStyleSheet("QDialog { background: #0F172A; }");

    QVBoxLayout *externo = new QVBoxLayout(this);
    externo->setContentsMargins(22, 22, 22, 22);

    QFrame *card = new QFrame;
    card->setObjectName("loginCard");
    card->setStyleSheet(
        "#loginCard { background: #FFFFFF; border-radius: 16px; border: none; }");
    externo->addWidget(card);

    QVBoxLayout *mainLayout = new QVBoxLayout(card);
    mainLayout->setContentsMargins(32, 30, 32, 24);
    mainLayout->setSpacing(6);

    QLabel *badge = new QLabel("EJ");
    badge->setFixedSize(56, 56);
    badge->setAlignment(Qt::AlignCenter);
    badge->setStyleSheet(
        "background: #2563EB; color: #FFFFFF; border-radius: 28px;"
        " font-size: 18px; font-weight: 700;");
    mainLayout->addWidget(badge, 0, Qt::AlignHCenter);
    mainLayout->addSpacing(8);

    QLabel *titleLabel = new QLabel("EJM");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 22px; font-weight: 700; color: #0F172A;");
    mainLayout->addWidget(titleLabel);

    QLabel *subtitleLabel = new QLabel("Sistema de Gestão Empresarial");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("font-size: 10px; color: #64748B;");
    mainLayout->addWidget(subtitleLabel);
    mainLayout->addSpacing(14);

    erroLabel = new QLabel;
    erroLabel->setObjectName("loginErro");
    erroLabel->setWordWrap(true);
    erroLabel->setAlignment(Qt::AlignCenter);
    erroLabel->setStyleSheet(
        "background: #FEF2F2; color: #B91C1C; border: 1px solid #FECACA;"
        " border-radius: 8px; padding: 8px 10px; font-size: 10px; font-weight: 600;");
    erroLabel->setVisible(false);
    mainLayout->addWidget(erroLabel);

    mainLayout->addSpacing(10);

    QLabel *raLabel = new QLabel("Registro Acadêmico (RA)");
    raLabel->setStyleSheet("font-weight: 600; font-size: 10px; color: #334155;");
    mainLayout->addWidget(raLabel);

    raInput = new QLineEdit;
    raInput->setPlaceholderText("Ex: 2024001");
    raInput->setMinimumHeight(38);
    mainLayout->addWidget(raInput);
    mainLayout->addSpacing(10);

    QLabel *senhaLabel = new QLabel("Senha");
    senhaLabel->setStyleSheet("font-weight: 600; font-size: 10px; color: #334155;");
    mainLayout->addWidget(senhaLabel);

    senhaInput = new QLineEdit;
    senhaInput->setEchoMode(QLineEdit::Password);
    senhaInput->setPlaceholderText("Digite sua senha");
    senhaInput->setMinimumHeight(38);
    mainLayout->addWidget(senhaInput);
    mainLayout->addSpacing(20);

    loginButton = new QPushButton("Entrar");
    loginButton->setCursor(Qt::PointingHandCursor);
    loginButton->setMinimumHeight(40);
    loginButton->setStyleSheet(
        "QPushButton { background: #2563EB; color: #FFFFFF; border: none; border-radius: 8px;"
        " font-size: 12px; font-weight: 600; }"
        "QPushButton:hover { background: #1D4ED8; }"
        "QPushButton:pressed { background: #1E40AF; }"
        "QPushButton:disabled { background: #93C5FD; color: #FFFFFF; }");
    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::attemptLogin);
    mainLayout->addWidget(loginButton);

    QPushButton *cancelBtn = new QPushButton("Cancelar");
    cancelBtn->setCursor(Qt::PointingHandCursor);
    cancelBtn->setStyleSheet(
        "QPushButton { background: transparent; color: #64748B; border: none;"
        " padding: 6px; font-size: 11px; }"
        "QPushButton:hover { color: #0F172A; }");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    mainLayout->addWidget(cancelBtn);

    mainLayout->addStretch();

    QLabel *hint = new QLabel("Acesso restrito à diretoria da empresa júnior");
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("font-size: 9px; color: #94A3B8;");
    mainLayout->addWidget(hint);

    connect(senhaInput, &QLineEdit::returnPressed, this, &LoginWindow::attemptLogin);
    connect(raInput, &QLineEdit::returnPressed, this, [this]() { senhaInput->setFocus(); });
}

void LoginWindow::attemptLogin()
{
    QString ra = raInput->text().trimmed();
    QString senha = senhaInput->text();

    erroLabel->setVisible(false);

    if (ra.isEmpty() || senha.isEmpty()) {
        erroLabel->setText("Preencha todos os campos.");
        erroLabel->setVisible(true);
        (ra.isEmpty() ? raInput : senhaInput)->setFocus();
        return;
    }

    loginButton->setEnabled(false);
    loginButton->setText("Entrando...");
    apiClient->login(ra, senha);
}
