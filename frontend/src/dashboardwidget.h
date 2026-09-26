#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include "api_client.h"

class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(ApiClient *client, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onDataReceived(const QJsonObject &data);

private:
    void setupUI();
    QWidget* createCard(const QString &title, QLabel **valueLabel);

    ApiClient *apiClient;
    QTableWidget *projetosTable;
    QLabel *totalProjetosLabel;
    QLabel *emAndamentoLabel;
    QLabel *concluidosLabel;
    QLabel *valorTotalLabel;
    QLabel *colaboradoresLabel;
    QLabel *clientesAtivosLabel;
};

#endif // DASHBOARDWIDGET_H
