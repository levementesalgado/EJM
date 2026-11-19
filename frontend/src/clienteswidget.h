#ifndef CLIENTESWIDGET_H
#define CLIENTESWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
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
    void onClienteCreated(const QJsonObject &data);
    void onRegistroAtualizado(const QString &recurso);
    void onFilterChanged();
    void onItemChanged(QTableWidgetItem *item);

private:
    void setupUI();
    void populateTable(const QJsonArray &clientes);
    void applyFilter();
    void abrirDialogoNovoCliente();

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
    QJsonArray allClientes;
    bool carregando;
};

#endif // CLIENTESWIDGET_H
