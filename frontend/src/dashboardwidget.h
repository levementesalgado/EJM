#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QJsonObject>
#include <QJsonArray>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include "api_client.h"

using namespace QtCharts;

class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(ApiClient *client, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onDataReceived(const QJsonObject &data);
    void onGraficosReceived(const QJsonObject &data);

private:
    void setupUI();
    QWidget* criarKpi(const QString &titulo, const QColor &cor, QLabel **valor, QLabel **detalhe);
    QWidget* criarChartCard(QChart *chart, const QString &titulo, const QString &subtitulo, int altura = 255);
    QWidget* criarSecao(const QString &titulo, const QString &descricao);

    void atualizarInsights(const QJsonObject &resumo);

    void popularFinanceiroMensal(const QJsonArray &itens);
    void popularFinanceiroAcumulado(const QJsonArray &itens);
    void popularFinanceiroTipo(const QJsonArray &itens);
    void popularFinanceiroCategoria(const QJsonArray &itens);
    void popularFinanceiroProjeto(const QJsonArray &itens);
    void popularProjetosStatus(const QJsonArray &itens);
    void popularProjetosValorStatus(const QJsonArray &itens);
    void popularPipeline(const QJsonArray &itens);
    void popularProjetosArea(const QJsonArray &itens);
    void popularProjetosMes(const QJsonArray &itens);
    void popularProjetosPrazo(const QJsonArray &itens);
    void popularProjetosCliente(const QJsonArray &itens);
    void popularContratos(const QJsonArray &itens);
    void popularHoras(const QJsonArray &itens);
    void popularCursos(const QJsonArray &itens);
    void popularProspeccoes(const QJsonArray &itens);

    ApiClient *apiClient;
    QTableWidget *projetosTable;
    QLabel *atualizadoLabel;
    QLabel *insightsLabel;

    QChart *financeiroMensalChart;
    QChart *financeiroAcumuladoChart;
    QChart *financeiroTipoChart;
    QChart *financeiroCategoriaChart;
    QChart *financeiroProjetoChart;
    QChart *projetosStatusChart;
    QChart *projetosValorStatusChart;
    QChart *pipelineChart;
    QChart *projetosAreaChart;
    QChart *projetosMesChart;
    QChart *projetosPrazoChart;
    QChart *projetosClienteChart;
    QChart *contratosChart;
    QChart *horasChart;
    QChart *colaboradoresCursoChart;
    QChart *prospeccaoChart;

    // KPIs
    QLabel *receitaLabel;
    QLabel *receitaDetalhe;
    QLabel *despesasLabel;
    QLabel *despesasDetalhe;
    QLabel *saldoLabel;
    QLabel *saldoDetalhe;
    QLabel *pipelineLabel;
    QLabel *pipelineDetalhe;
    QLabel *projetosAtivosLabel;
    QLabel *projetosAtivosDetalhe;
    QLabel *clientesLabel;
    QLabel *clientesDetalhe;
    QLabel *equipeLabel;
    QLabel *equipeDetalhe;
    QLabel *prospeccoesLabel;
    QLabel *prospeccoesDetalhe;
};

#endif // DASHBOARDWIDGET_H
