#include "mainwindow.h"
#include "dashboardwidget.h"
#include "projetoswidget.h"
#include "clienteswidget.h"
#include "colaboradoreswidget.h"
#include "prospeccaowidget.h"
#include <QMenuBar>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QWidget>
#include <QFrame>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , apiClient(new ApiClient(this))
{
    setupUI();
    setupSidebar();
    setWindowTitle("EJM - Sistema de Gestão");
    resize(1300, 800);

    statusBar()->showMessage("Pronto");
}

MainWindow::~MainWindow() {}

void MainWindow::setAuthToken(const QString &token)
{
    authToken = token;
    apiClient->setAuthToken(token);
}

void MainWindow::setUserInfo(const QJsonObject &user)
{
    userInfo = user;
    statusBar()->showMessage("Logado como: " + user["nome"].toString() + " (" + user["cargo"].toString() + ")");
}

void MainWindow::setupUI()
{
    QWidget *central = new QWidget;
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    stackedWidget = new QStackedWidget;
    mainLayout->addWidget(stackedWidget);

    setCentralWidget(central);
}

void MainWindow::setupSidebar()
{
    QWidget *sidebar = new QWidget;
    sidebar->setFixedWidth(200);
    sidebar->setStyleSheet("QWidget { background: #2c3e50; }");
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(0);

    QLabel *logo = new QLabel("EJM");
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("font-size: 24px; font-weight: bold; color: white; padding: 20px; background: #1a252f;");
    sidebarLayout->addWidget(logo);

    auto createSidebarButton = [this](const QString &text, void (MainWindow::*slot)()) -> QPushButton* {
        QPushButton *btn = new QPushButton(text);
        btn->setStyleSheet("QPushButton { color: white; text-align: left; padding: 12px 20px; border: none; font-size: 14px; } QPushButton:hover { background: #34495e; }");
        connect(btn, &QPushButton::clicked, this, slot);
        return btn;
    };

    dashboardWidget = new DashboardWidget(apiClient);
    projetosWidget = new ProjetosWidget(apiClient);
    clientesWidget = new ClientesWidget(apiClient);
    colaboradoresWidget = new ColaboradoresWidget(apiClient);
    prospeccaoWidget = new ProspeccaoWidget(apiClient);

    stackedWidget->addWidget(dashboardWidget);
    stackedWidget->addWidget(projetosWidget);
    stackedWidget->addWidget(clientesWidget);
    stackedWidget->addWidget(colaboradoresWidget);
    stackedWidget->addWidget(prospeccaoWidget);

    sidebarLayout->addWidget(createSidebarButton("Dashboard", &MainWindow::showDashboard));
    sidebarLayout->addWidget(createSidebarButton("Projetos", &MainWindow::showProjetos));
    sidebarLayout->addWidget(createSidebarButton("Clientes", &MainWindow::showClientes));
    sidebarLayout->addWidget(createSidebarButton("Colaboradores", &MainWindow::showColaboradores));
    sidebarLayout->addWidget(createSidebarButton("Prospecção", &MainWindow::showProspeccao));
    sidebarLayout->addStretch();

    QPushButton *logoutBtn = new QPushButton("Sair");
    logoutBtn->setStyleSheet("QPushButton { color: #e74c3c; text-align: left; padding: 12px 20px; border: none; font-size: 14px; } QPushButton:hover { background: #34495e; }");
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::logout);
    sidebarLayout->addWidget(logoutBtn);

    centralWidget()->layout()->addWidget(sidebar);
}

void MainWindow::showDashboard() { stackedWidget->setCurrentIndex(0); dashboardWidget->refresh(); }
void MainWindow::showProjetos() { stackedWidget->setCurrentIndex(1); projetosWidget->refresh(); }
void MainWindow::showClientes() { stackedWidget->setCurrentIndex(2); clientesWidget->refresh(); }
void MainWindow::showColaboradores() { stackedWidget->setCurrentIndex(3); colaboradoresWidget->refresh(); }
void MainWindow::showProspeccao() { stackedWidget->setCurrentIndex(4); prospeccaoWidget->refresh(); }

void MainWindow::logout()
{
    authToken.clear();
    apiClient->setAuthToken("");
    close();
}
