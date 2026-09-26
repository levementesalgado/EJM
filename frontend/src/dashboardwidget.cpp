#include "dashboardwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QGroupBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>

using namespace QtCharts;

DashboardWidget::DashboardWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
    , chartsPopulated(false)
{
    setupUI();
    connect(apiClient, &ApiClient::dashboardReceived, this, &DashboardWidget::onDataReceived);
}

void DashboardWidget::refresh()
{
    apiClient->getDashboard();
}

void DashboardWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(6);

    QLabel *title = new QLabel("Painel de Controle");
    title->setStyleSheet("font-size: 14px; font-weight: bold; color: #000; font-family: Tahoma;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *cardsLayout = new QHBoxLayout;
    cardsLayout->setSpacing(4);
    cardsLayout->addWidget(createCard("Total Projetos", &totalProjetosLabel));
    cardsLayout->addWidget(createCard("Pendentes", &pendentesLabel));
    cardsLayout->addWidget(createCard("Em Andamento", &emAndamentoLabel));
    cardsLayout->addWidget(createCard("Concluídos", &concluidosLabel));
    cardsLayout->addWidget(createCard("Valor Total (R$)", &valorTotalLabel));
    cardsLayout->addWidget(createCard("Colaboradores", &colaboradoresLabel));
    cardsLayout->addWidget(createCard("Clientes", &clientesLabel));
    mainLayout->addLayout(cardsLayout);

    QHBoxLayout *chartsLayout = new QHBoxLayout;
    chartsLayout->setSpacing(6);

    QGroupBox *projGroupBox = new QGroupBox("Projetos por Status");
    QVBoxLayout *projChartLayout = new QVBoxLayout(projGroupBox);
    projetosChart = new QChart;
    projetosChart->setAnimationOptions(QChart::SeriesAnimations);
    projetosChart->legend()->setVisible(false);
    projetosChart->setBackgroundBrush(QBrush(QColor(255, 255, 255)));
    projetosChart->setMargins(QMargins(4, 4, 4, 4));
    QChartView *projChartView = new QChartView(projetosChart);
    projChartView->setRenderHint(QPainter::Antialiasing);
    projChartView->setMinimumHeight(200);
    projChartLayout->addWidget(projChartView);
    chartsLayout->addWidget(projGroupBox);

    QGroupBox *finGroupBox = new QGroupBox("Financeiro");
    QVBoxLayout *finChartLayout = new QVBoxLayout(finGroupBox);
    financeiroChart = new QChart;
    financeiroChart->setAnimationOptions(QChart::SeriesAnimations);
    financeiroChart->legend()->setVisible(true);
    financeiroChart->legend()->setAlignment(Qt::AlignBottom);
    financeiroChart->setBackgroundBrush(QBrush(QColor(255, 255, 255)));
    financeiroChart->setMargins(QMargins(4, 4, 4, 4));
    QChartView *finChartView = new QChartView(financeiroChart);
    finChartView->setRenderHint(QPainter::Antialiasing);
    finChartView->setMinimumHeight(200);
    finChartLayout->addWidget(finChartView);
    chartsLayout->addWidget(finGroupBox);

    mainLayout->addLayout(chartsLayout);

    QGroupBox *recentGroupBox = new QGroupBox("Projetos Recentes");
    QVBoxLayout *recentLayout = new QVBoxLayout(recentGroupBox);
    projetosTable = new QTableWidget;
    projetosTable->setColumnCount(4);
    projetosTable->setHorizontalHeaderLabels({"Título", "Status", "Cliente", "Valor"});
    projetosTable->horizontalHeader()->setStretchLastSection(true);
    projetosTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    projetosTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    projetosTable->setAlternatingRowColors(true);
    projetosTable->verticalHeader()->setVisible(false);
    projetosTable->setMaximumHeight(180);
    recentLayout->addWidget(projetosTable);
    mainLayout->addWidget(recentGroupBox);
}

QWidget* DashboardWidget::createCard(const QString &title, QLabel **valueLabel)
{
    QWidget *card = new QWidget;
    card->setStyleSheet("QWidget { border: 1px solid #ACA899; background: white; }");
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(6, 4, 6, 4);

    QLabel *titleLabel = new QLabel(title);
    titleLabel->setStyleSheet("font-size: 9px; color: #666; font-family: Tahoma;");
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    *valueLabel = new QLabel("--");
    (*valueLabel)->setStyleSheet("font-size: 16px; font-weight: bold; color: #2A56A5; font-family: Tahoma;");
    (*valueLabel)->setAlignment(Qt::AlignCenter);
    layout->addWidget(*valueLabel);

    return card;
}

void DashboardWidget::onDataReceived(const QJsonObject &data)
{
    QJsonObject projetos = data["projetos"].toObject();
    totalProjetosLabel->setText(QString::number(projetos["total"].toInt()));
    pendentesLabel->setText(QString::number(projetos["pendentes"].toInt()));
    emAndamentoLabel->setText(QString::number(projetos["em_andamento"].toInt()));
    concluidosLabel->setText(QString::number(projetos["concluidos"].toInt()));
    double valor = projetos["valor_total"].toDouble();
    valorTotalLabel->setText(QString::number(valor, 'f', 0));

    QJsonObject clientes = data["clientes"].toObject();
    clientesLabel->setText(QString::number(clientes["total"].toInt()));
    colaboradoresLabel->setText(QString::number(data["colaboradores"].toObject()["total"].toInt()));

    // Clear old chart data
    projetosChart->removeAllSeries();
    for (auto axis : projetosChart->axes()) {
        projetosChart->removeAxis(axis);
        delete axis;
    }

    // Bar chart: projetos by status
    QBarSeries *barSeries = new QBarSeries;
    QBarSet *pendSet = new QBarSet("Pendente");
    QBarSet *aprovSet = new QBarSet("Aprovado");
    QBarSet *andSet = new QBarSet("Em Andamento");
    QBarSet *concSet = new QBarSet("Concluído");
    QBarSet *repSet = new QBarSet("Reprovado");

    pendSet->append(projetos["pendentes"].toInt());
    aprovSet->append(projetos["aprovados"].toInt());
    andSet->append(projetos["em_andamento"].toInt());
    concSet->append(projetos["concluidos"].toInt());
    repSet->append(projetos["reprovados"].toInt());

    pendSet->setBrush(QBrush(QColor(255, 193, 7)));
    aprovSet->setBrush(QBrush(QColor(40, 167, 69)));
    andSet->setBrush(QBrush(QColor(0, 123, 255)));
    concSet->setBrush(QBrush(QColor(23, 162, 184)));
    repSet->setBrush(QBrush(QColor(220, 53, 69)));

    barSeries->append(pendSet);
    barSeries->append(aprovSet);
    barSeries->append(andSet);
    barSeries->append(concSet);
    barSeries->append(repSet);

    projetosChart->addSeries(barSeries);

    QStringList categories;
    categories << "Projetos";
    QBarCategoryAxis *axisX = new QBarCategoryAxis;
    axisX->append(categories);
    projetosChart->addAxis(axisX, Qt::AlignBottom);
    barSeries->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis;
    axisY->setMin(0);
    axisY->setLabelFormat("%d");
    projetosChart->addAxis(axisY, Qt::AlignLeft);
    barSeries->attachAxis(axisY);

    // Clear old pie chart
    financeiroChart->removeAllSeries();

    // Pie chart: financeiro
    QJsonObject financeiro = data["financeiro"].toObject();
    QPieSeries *pieSeries = new QPieSeries;
    pieSeries->append("Receitas", financeiro["receitas"].toDouble());
    pieSeries->append("Despesas Pessoais", financeiro["despesas_pessoais"].toDouble());
    pieSeries->append("Despesas Fixas", financeiro["despesas_fixas"].toDouble());
    pieSeries->append("Lucro", financeiro["lucro"].toDouble());

    QList<QPieSlice*> slices = pieSeries->slices();
    if (slices.size() > 0) slices[0]->setBrush(QBrush(QColor(40, 167, 69)));
    if (slices.size() > 1) slices[1]->setBrush(QBrush(QColor(255, 193, 7)));
    if (slices.size() > 2) slices[2]->setBrush(QBrush(QColor(220, 53, 69)));
    if (slices.size() > 3) slices[3]->setBrush(QBrush(QColor(0, 123, 255)));

    for (QPieSlice *s : slices)
        s->setLabelVisible(true);

    financeiroChart->addSeries(pieSeries);

    // Table: projetos recentes
    QJsonArray recentes = projetos["recentes"].toArray();
    projetosTable->setRowCount(recentes.size());
    for (int i = 0; i < recentes.size(); i++) {
        QJsonObject p = recentes[i].toObject();
        projetosTable->setItem(i, 0, new QTableWidgetItem(p["titulo"].toString()));
        projetosTable->setItem(i, 1, new QTableWidgetItem(p["status"].toString()));
        projetosTable->setItem(i, 2, new QTableWidgetItem(p["cliente"].toString()));
        projetosTable->setItem(i, 3, new QTableWidgetItem(QString("R$ %1").arg(p["valor"].toDouble(), 0, 'f', 2)));
    }
    projetosTable->resizeColumnsToContents();
}
