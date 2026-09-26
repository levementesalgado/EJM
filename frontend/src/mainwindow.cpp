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

static const char *WIN2K_STYLE = R"(
    QMainWindow, QDialog {
        background: #ECE9D8;
    }
    QWidget {
        font-family: Tahoma, Arial, sans-serif;
        font-size: 11px;
        color: #000000;
    }
    QMenuBar {
        background: #ECE9D8;
        border-bottom: 1px solid #ACA899;
        padding: 1px;
    }
    QMenuBar::item {
        padding: 3px 8px;
        background: transparent;
    }
    QMenuBar::item:selected {
        background: #316AC5;
        color: white;
    }
    QMenu {
        background: #ECE9D8;
        border: 1px solid #ACA899;
    }
    QMenu::item:selected {
        background: #316AC5;
        color: white;
    }
    QStatusBar {
        background: #ECE9D8;
        border-top: 1px solid #ACA899;
        font-size: 11px;
        color: #000;
    }
    QPushButton {
        background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #ECE9D8);
        border: 1px solid #ACA899;
        border-radius: 3px;
        padding: 3px 10px;
        font-size: 11px;
        min-height: 20px;
        color: #000;
    }
    QPushButton:hover {
        background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #D6D2C2);
        border: 1px solid #316AC5;
    }
    QPushButton:pressed {
        background: #D6D2C2;
        border: 1px inset #ACA899;
    }
    QPushButton:disabled {
        color: #ACA899;
        background: #ECE9D8;
        border: 1px solid #D2CDB8;
    }
    QLineEdit {
        background: white;
        border: 1px solid #7F9DB9;
        padding: 3px 4px;
        font-size: 11px;
        border-radius: 0px;
    }
    QLineEdit:focus {
        border: 1px solid #316AC5;
    }
    QTableWidget {
        background: white;
        gridline-color: #D2CDB8;
        border: 1px solid #ACA899;
        font-size: 11px;
        selection-background-color: #316AC5;
        selection-color: white;
    }
    QTableWidget::item {
        padding: 2px 4px;
    }
    QTableWidget::item:alternate {
        background: #F1EFE2;
    }
    QHeaderView::section {
        background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #ECE9D8);
        border: 1px solid #ACA899;
        padding: 4px 6px;
        font-weight: bold;
        font-size: 11px;
        color: #000;
    }
    QHeaderView::section:pressed {
        background: #D6D2C2;
    }
    QComboBox {
        background: white;
        border: 1px solid #7F9DB9;
        padding: 2px 4px;
        font-size: 11px;
    }
    QComboBox::drop-down {
        border: 1px solid #ACA899;
        width: 16px;
    }
    QGroupBox {
        font-weight: bold;
        border: 1px solid #ACA899;
        margin-top: 8px;
        padding: 8px 4px 4px 4px;
        background: white;
    }
    QGroupBox::title {
        subcontrol-origin: margin;
        left: 10px;
        padding: 0 3px;
        color: #000;
    }
    QScrollArea {
        border: none;
        background: white;
    }
    QScrollBar:vertical {
        background: #ECE9D8;
        width: 17px;
        border: 1px solid #ACA899;
    }
    QScrollBar::handle:vertical {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #fff, stop:1 #ECE9D8);
        border: 1px solid #ACA899;
        min-height: 20px;
        border-radius: 2px;
    }
    QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
        background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #ECE9D8);
        border: 1px solid #ACA899;
        height: 17px;
    }
    QFrame[frameShape="4"] {
        color: #ACA899;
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
    resize(1100, 750);

    statusBar()->showMessage("Pronto");
    menuBar()->addMenu("&Arquivo")->addAction("Sair", this, &MainWindow::logout);
    menuBar()->addMenu("&Ajuda")->addAction("Sobre", this, [](){});
}

MainWindow::~MainWindow() {}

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
        btn->setStyleSheet("QPushButton { text-align: left; padding: 5px 8px; font-size: 11px; border: none; background: transparent; } QPushButton:hover { background: #D6DFF7; border: 1px solid #C1D2EE; }");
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
