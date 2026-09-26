#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QMenuBar>
#include <QJsonObject>
#include "api_client.h"

class DashboardWidget;
class ProjetosWidget;
class ClientesWidget;
class ColaboradoresWidget;
class ProspeccaoWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void setAuthToken(const QString &token);
    void setUserInfo(const QJsonObject &user);

private slots:
    void showDashboard();
    void showProjetos();
    void showClientes();
    void showColaboradores();
    void showProspeccao();
    void logout();

private:
    void setupUI();
    void setupSidebar();

    QStackedWidget *stackedWidget;
    ApiClient *apiClient;
    QString authToken;
    QJsonObject userInfo;

    DashboardWidget *dashboardWidget;
    ProjetosWidget *projetosWidget;
    ClientesWidget *clientesWidget;
    ColaboradoresWidget *colaboradoresWidget;
    ProspeccaoWidget *prospeccaoWidget;
};

#endif // MAINWINDOW_H
