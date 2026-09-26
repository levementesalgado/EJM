#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QJsonObject>
#include "api_client.h"

class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(ApiClient *client, QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    void setupUI();
    void updateCards(const QJsonObject &data);

    ApiClient *apiClient;
    QLabel *projetosTotalLabel;
    QLabel *projetosAndamentoLabel;
    QLabel *clientesLabel;
    QLabel *colaboradoresLabel;
    QLabel *saldoLabel;
    QLabel *prospeccoesLabel;
};

#endif // DASHBOARDWIDGET_H
