#ifndef PROJETOSWIDGET_H
#define PROJETOSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QJsonObject>
#include "api_client.h"

class ProjetosWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProjetosWidget(ApiClient *client, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onNovoProjeto();
    void onAprovar();
    void onReprovar();
    void onIniciar();
    void onConcluir();
    void onSearch(const QString &text);
    void onStatusFilter(const QString &status);
    void onDataReceived(const QJsonObject &data);

private:
    void setupUI();
    void populateTable(const QJsonArray &projetos);

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
    QComboBox *statusFilter;
    QPushButton *aprovarBtn;
    QPushButton *reprovarBtn;
    QPushButton *iniciarBtn;
    QPushButton *concluirBtn;
};

#endif // PROJETOSWIDGET_H
