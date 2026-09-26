#ifndef PROJETOSWIDGET_H
#define PROJETOSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QJsonDocument>
#include <QJsonArray>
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
    void onDataReceived(const QJsonDocument &data);
    void onFilterChanged();

private:
    void setupUI();
    void populateTable(const QJsonArray &projetos);
    void applyFilter();

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
    QComboBox *statusFilter;
    QPushButton *aprovarBtn;
    QPushButton *reprovarBtn;
    QPushButton *iniciarBtn;
    QPushButton *concluirBtn;
    QJsonArray allProjetos;
};

#endif // PROJETOSWIDGET_H
