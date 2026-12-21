#ifndef PROSPECCAOOWIDGET_H
#define PROSPECCAOOWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "api_client.h"

class ProspeccaoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProspeccaoWidget(ApiClient *client, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onAnalisar();
    void onRastrear();
    void onRastreada(const QJsonObject &data);
    void onConverter();
    void onPerder();
    void onDataReceived(const QJsonDocument &data);
    void onFilterChanged();

private:
    void setupUI();
    void populateTable(const QJsonArray &prospeccoes);
    void applyFilter();
    int idSelecionado() const;

    ApiClient *apiClient;
    QTableWidget *table;
    QComboBox *statusFilter;
    QJsonArray allProspeccoes;
};

#endif // PROSPECCAOOWIDGET_H
