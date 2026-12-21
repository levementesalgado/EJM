#ifndef FINANCEIROSWIDGET_H
#define FINANCEIROSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QJsonArray>
#include <QJsonObject>
#include "api_client.h"

class FinanceirosWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FinanceirosWidget(ApiClient *client, QWidget *parent = nullptr);

    void definirPermissaoGerenciar(bool permitido);

public slots:
    void refresh();

private slots:
    void onNovoLancamento();
    void onDataReceived(const QJsonObject &data);
    void onFinanceiroCreated(const QJsonObject &data);
    void onRegistroAtualizado(const QString &recurso);
    void onProjetosReceived(const QJsonDocument &data);
    void onFilterChanged();
    void onItemChanged(QTableWidgetItem *item);

private:
    void setupUI();
    void populateTable(const QJsonArray &financeiros);
    void atualizarResumo(const QJsonObject &resumo);
    void applyFilter();
    void abrirDialogoNovoLancamento();

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
    QComboBox *tipoFilter;
    QPushButton *novoBtn;
    QLabel *resumoLabel;
    QJsonArray allFinanceiros;
    QJsonArray allProjetos;
    QJsonObject resumo;
    bool carregando;
    bool podeGerenciar;
};

#endif // FINANCEIROSWIDGET_H
