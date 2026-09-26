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
#include <QApplication>

static const char *BTN_NORMAL = "QPushButton { text-align: left; padding: 5px 8px; font-size: 11px; border: none; background: transparent; } QPushButton:hover { background: #D6DFF7; border: 1px solid #C1D2EE; }";
static const char *BTN_SELECTED = "QPushButton { text-align: left; padding: 5px 8px; font-size: 11px; border: none; background: #316AC5; color: white; }";

MainWindow::MainWindow(const QString &token, const QJsonObject &user, QWidget *parent)
    : QMainWindow(parent)
    , apiClient(new ApiClient(this))
    , selectedButtonIndex(-1)
{
    apiClient->setAuthToken(token);

    setupUI();
    setupSidebar();
    setWindowTitle("EJM - Sistema de Gestão Empresarial");
    resize(1100, 750);

    statusBar()->showMessage("Pronto");
    menuBar()->addMenu("&Arquivo")->addAction("Sair", this, &MainWindow::logout);
    menuBar()->addMenu("&Ajuda")->addAction("Sobre", this, [](){});
}

MainWindow::~MainWindow() {}

void MainWindow::selectButton(int index)
{
    if (selectedButtonIndex >= 0 && selectedButtonIndex < sidebarButtons.size())
        sidebarButtons[selectedButtonIndex]->setStyleSheet(BTN_NORMAL);
    selectedButtonIndex = index;
    if (index >= 0 && index < sidebarButtons.size())
        sidebarButtons[index]->setStyleSheet(BTN_SELECTED);
}

void MainWindow::setupUI()
{
    QWidget *central = new QWidget;
    central->setStyleSheet("background: white;");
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
    sidebar->setFixedWidth(180);
    sidebar->setStyleSheet("QWidget { background: #ECE9D8; border-right: 1px solid #ACA899; }");
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(4, 4, 4, 4);
    sidebarLayout->setSpacing(1);

    QLabel *logo = new QLabel("  EJM");
    logo->setStyleSheet("font-size: 14px; font-weight: bold; color: white; padding: 6px; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4479D4, stop:1 #2A56A5); border: 1px solid #1E4D8C; font-family: Tahoma;");

    sidebarLayout->addWidget(logo);
    sidebarLayout->addSpacing(4);

    auto createSidebarButton = [this](const QString &text, void (MainWindow::*slot)()) -> QPushButton* {
        QPushButton *btn = new QPushButton(text);
        btn->setStyleSheet(BTN_NORMAL);
        connect(btn, &QPushButton::clicked, this, slot);
        sidebarButtons.append(btn);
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

    sidebarLayout->addWidget(createSidebarButton("Painel de Controle", &MainWindow::showDashboard));
    sidebarLayout->addWidget(createSidebarButton("Projetos", &MainWindow::showProjetos));
    sidebarLayout->addWidget(createSidebarButton("Clientes", &MainWindow::showClientes));
    sidebarLayout->addWidget(createSidebarButton("Colaboradores", &MainWindow::showColaboradores));
    sidebarLayout->addWidget(createSidebarButton("Prospecção", &MainWindow::showProspeccao));
    sidebarLayout->addStretch();

    QPushButton *logoutBtn = new QPushButton("Sair do Sistema");
    logoutBtn->setStyleSheet("QPushButton { text-align: center; padding: 5px 8px; font-size: 11px; color: #C00; border: none; background: transparent; } QPushButton:hover { background: #F2DEDE; border: 1px solid #E0AAAA; }");
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::logout);
    sidebarLayout->addWidget(logoutBtn);

    centralWidget()->layout()->addWidget(sidebar);

    showDashboard();
}

void MainWindow::showDashboard() { selectButton(0); stackedWidget->setCurrentIndex(0); dashboardWidget->refresh(); }
void MainWindow::showProjetos() { selectButton(1); stackedWidget->setCurrentIndex(1); projetosWidget->refresh(); }
void MainWindow::showClientes() { selectButton(2); stackedWidget->setCurrentIndex(2); clientesWidget->refresh(); }
void MainWindow::showColaboradores() { selectButton(3); stackedWidget->setCurrentIndex(3); colaboradoresWidget->refresh(); }
void MainWindow::showProspeccao() { selectButton(4); stackedWidget->setCurrentIndex(4); prospeccaoWidget->refresh(); }

void MainWindow::logout()
{
    apiClient->setAuthToken("");
    close();
}
