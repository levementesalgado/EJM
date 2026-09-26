#ifndef COLABORADORESWIDGET_H
#define COLABORADORESWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QJsonDocument>
#include "api_client.h"

class ColaboradoresWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ColaboradoresWidget(ApiClient *client, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onDataReceived(const QJsonDocument &data);

private:
    void setupUI();
    void populateTable(const QJsonArray &colaboradores);

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
};

#endif // COLABORADORESWIDGET_H
