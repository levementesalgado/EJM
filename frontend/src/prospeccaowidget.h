#ifndef PROSPECCAOOWIDGET_H
#define PROSPECCAOOWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QJsonDocument>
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
    void onConverter();
    void onPerder();
    void onDataReceived(const QJsonDocument &data);

private:
    void setupUI();
    void populateTable(const QJsonArray &prospeccoes);

    ApiClient *apiClient;
    QTableWidget *table;
    QComboBox *statusFilter;
};

#endif // PROSPECCAOOWIDGET_H
