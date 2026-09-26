#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include "api_client.h"

using namespace QtCharts;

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
    QChart *projetosChart;
    QChart *financeiroChart;
    bool chartsPopulated;
    QLabel *totalProjetosLabel;
    QLabel *pendentesLabel;
    QLabel *emAndamentoLabel;
    QLabel *concluidosLabel;
    QLabel *valorTotalLabel;
    QLabel *colaboradoresLabel;
    QLabel *clientesLabel;
};

#endif // DASHBOARDWIDGET_H
