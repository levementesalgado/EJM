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
#include <QGroupBox>
#include <QToolBar>
#include <QApplication>

static const char *WIN2K_STYLE = R"(
    QMainWindow {
        background: #C0C0C0;
    }
    QWidget {
        font-family: Tahoma, Arial, sans-serif;
        font-size: 11px;
        color: #000000;
    }
    QMenuBar {
        background: #C0C0C0;
        border-bottom: 1px solid #808080;
        padding: 1px;
    }
    QMenuBar::item {
        padding: 3px 8px;
        background: transparent;
    }
    QMenuBar::item:selected {
        background: #0A246A;
        color: white;
    }
    QMenu {
        background: #C0C0C0;
        border: 1px solid #808080;
    }
    QMenu::item:selected {
        background: #0A246A;
        color: white;
    }
    QStatusBar {
        background: #C0C0C0;
        border-top: 1px solid #808080;
        font-size: 11px;
    }
    QPushButton {
        background: #C0C0C0;
        border: 2px outset #DFDFDF;
        padding: 4px 12px;
        font-size: 11px;
        min-height: 20px;
    }
    QPushButton:pressed {
        border: 2px inset #DFDFDF;
    }
    QPushButton:disabled {
        color: #808080;
        border: 2px outset #DFDFDF;
    }
    QLineEdit {
        background: white;
        border: 2px inset #DFDFDF;
        padding: 3px;
        font-size: 11px;
    }
    QTableWidget {
        background: white;
        gridline-color: #C0C0C0;
        border: 2px inset #DFDFDF;
        font-size: 11px;
        selection-background-color: #0A246A;
        selection-color: white;
    }
    QTableWidget::item {
        padding: 2px;
    }
    QHeaderView::section {
        background: #C0C0C0;
        border: 1px outset #DFDFDF;
        padding: 3px;
        font-weight: bold;
        font-size: 11px;
    }
    QComboBox {
        background: white;
        border: 2px inset #DFDFDF;
        padding: 2px;
        font-size: 11px;
    }
    QGroupBox {
        font-weight: bold;
        border: 1px solid #808080;
        margin-top: 8px;
        padding-top: 8px;
    }
    QGroupBox::title {
        subcontrol-origin: margin;
        left: 10px;
        padding: 0 3px;
    }
    QFrame[frameShape="4"] {
        color: #808080;
    }
    QScrollBar:vertical {
        background: #C0C0C0;
        width: 16px;
        border: 1px solid #808080;
    }
    QScrollBar::handle:vertical {
        background: #C0C0C0;
        border: 2px outset #DFDFDF;
        min-height: 20px;
    }
    QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
        background: #C0C0C0;
        border: 2px outset #DFDFDF;
        height: 16px;
    }
)";

MainWindow::MainWindow(const QString &token, const QJsonObject &user, QWidget *parent)
    : QMainWindow(parent)
    , apiClient(new ApiClient(this))
{
    apiClient->setAuthToken(token);
    qApp->setStyleSheet(WIN2K_STYLE);

    setupUI();
    setupSidebar();
    setWindowTitle("EJM - Sistema de Gestão Empresarial");
    resize(1024, 768);

    statusBar()->showMessage("Pronto");
    menuBar()->addMenu("&Arquivo")->addAction("Sair", this, &MainWindow::logout);
    menuBar()->addMenu("&Ajuda")->addAction("Sobre", this, [](){});
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    QWidget *central = new QWidget;
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(2, 2, 2, 2);
    mainLayout->setSpacing(2);

    stackedWidget = new QStackedWidget;
    mainLayout->addWidget(stackedWidget);

    setCentralWidget(central);
}

void MainWindow::setupSidebar()
{
    QWidget *sidebar = new QWidget;
    sidebar->setFixedWidth(160);
    sidebar->setStyleSheet("QWidget { background: #C0C0C0; border-right: 1px solid #808080; }");
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(4, 4, 4, 4);
    sidebarLayout->setSpacing(2);

    QLabel *logo = new QLabel(" EJM");
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("font-size: 16px; font-weight: bold; color: #000080; padding: 8px; background: #0A246A; color: white; border: 2px outset #DFDFDF; font-family: Tahoma;");

    QLabel *subtitle = new QLabel("Empresa Júnior");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("font-size: 9px; color: #000080; padding: 2px; font-family: Tahoma;");

    sidebarLayout->addWidget(logo);
    sidebarLayout->addWidget(subtitle);
    sidebarLayout->addSpacing(8);

    auto createSidebarButton = [this](const QString &text, void (MainWindow::*slot)()) -> QPushButton* {
        QPushButton *btn = new QPushButton(text);
        btn->setStyleSheet("QPushButton { text-align: left; padding: 6px 8px; font-size: 11px; border: none; background: #C0C0C0; } QPushButton:hover { background: #0A246A; color: white; }");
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

    QPushButton *logoutBtn = new QPushButton("Sair do Sistema");
    logoutBtn->setStyleSheet("QPushButton { text-align: center; padding: 6px 8px; font-size: 11px; color: #800000; border: none; } QPushButton:hover { background: #800000; color: white; }");
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::logout);
    sidebarLayout->addWidget(logoutBtn);

    centralWidget()->layout()->addWidget(sidebar);

    showDashboard();
}

void MainWindow::showDashboard() { stackedWidget->setCurrentIndex(0); dashboardWidget->refresh(); }
void MainWindow::showProjetos() { stackedWidget->setCurrentIndex(1); projetosWidget->refresh(); }
void MainWindow::showClientes() { stackedWidget->setCurrentIndex(2); clientesWidget->refresh(); }
void MainWindow::showColaboradores() { stackedWidget->setCurrentIndex(3); colaboradoresWidget->refresh(); }
void MainWindow::showProspeccao() { stackedWidget->setCurrentIndex(4); prospeccaoWidget->refresh(); }

void MainWindow::logout()
{
    apiClient->setAuthToken("");
    close();
}
