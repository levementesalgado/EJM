#ifndef CLIENTESWIDGET_H
#define CLIENTESWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QJsonDocument>
#include "api_client.h"

class ClientesWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ClientesWidget(ApiClient *client, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onNovoCliente();
    void onDataReceived(const QJsonDocument &data);

private:
    void setupUI();
    void populateTable(const QJsonArray &clientes);

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
};

#endif // CLIENTESWIDGET_H
