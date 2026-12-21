#ifndef CONTRATOSWIDGET_H
#define CONTRATOSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "api_client.h"

class ContratosWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ContratosWidget(ApiClient *client, QWidget *parent = nullptr);

    void definirPermissaoGerenciar(bool permitido);

public slots:
    void refresh();

private slots:
    void onNovoContrato();
    void onDataReceived(const QJsonDocument &data);
    void onContratoCreated(const QJsonObject &data);
    void onRegistroAtualizado(const QString &recurso);
    void onProjetosReceived(const QJsonDocument &data);
    void onFilterChanged();
    void onItemChanged(QTableWidgetItem *item);

private:
    void setupUI();
    void populateTable(const QJsonArray &contratos);
    void applyFilter();
    void abrirDialogoNovoContrato();

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
    QComboBox *statusFilter;
    QPushButton *novoBtn;
    QJsonArray allContratos;
    QJsonArray allProjetos;
    bool carregando;
    bool podeGerenciar;
};

#endif // CONTRATOSWIDGET_H
