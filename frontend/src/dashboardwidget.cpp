#include "dashboardwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QJsonArray>
#include <QJsonObject>
#include <QHeaderView>

DashboardWidget::DashboardWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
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

    QLabel *title = new QLabel("Painel de Controle");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #000080; font-family: Tahoma;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *cardsLayout = new QHBoxLayout;

    struct CardInfo { QString title; QLabel **value; };
    cardsLayout->addWidget(createCard("Total Projetos", &totalProjetosLabel));
    cardsLayout->addWidget(createCard("Em Andamento", &emAndamentoLabel));
    cardsLayout->addWidget(createCard("Concluídos", &concluidosLabel));
    cardsLayout->addWidget(createCard("Valor Total", &valorTotalLabel));
    cardsLayout->addWidget(createCard("Colaboradores", &colaboradoresLabel));
    cardsLayout->addWidget(createCard("Clientes Ativos", &clientesAtivosLabel));

    mainLayout->addLayout(cardsLayout);
    mainLayout->addSpacing(12);

    QFrame *line2 = new QFrame;
    line2->setFrameShape(QFrame::HLine);
    line2->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line2);

    QLabel *recentTitle = new QLabel("Projetos Recentes");
    recentTitle->setStyleSheet("font-size: 12px; font-weight: bold; color: #000080; margin-top: 8px; font-family: Tahoma;");
    mainLayout->addWidget(recentTitle);

    projetosTable = new QTableWidget;
    projetosTable->setColumnCount(4);
    projetosTable->setHorizontalHeaderLabels({"Título", "Status", "Cliente", "Valor"});
    projetosTable->horizontalHeader()->setStretchLastSection(true);
    projetosTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    projetosTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    projetosTable->setAlternatingRowColors(true);
    projetosTable->verticalHeader()->setVisible(false);
    mainLayout->addWidget(projetosTable);

    mainLayout->addStretch();
}

QWidget* DashboardWidget::createCard(const QString &title, QLabel **valueLabel)
{
    QWidget *card = new QWidget;
    card->setStyleSheet("QWidget { border: 2px outset #DFDFDF; background: #C0C0C0; padding: 8px; }");
    QVBoxLayout *layout = new QVBoxLayout(card);

    QLabel *titleLabel = new QLabel(title);
    titleLabel->setStyleSheet("font-size: 10px; color: #808080; font-weight: bold; font-family: Tahoma;");
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    *valueLabel = new QLabel("--");
    (*valueLabel)->setStyleSheet("font-size: 18px; font-weight: bold; color: #000080; font-family: Tahoma;");
    (*valueLabel)->setAlignment(Qt::AlignCenter);
    layout->addWidget(*valueLabel);

    return card;
}

void DashboardWidget::onDataReceived(const QJsonObject &data)
{
    QJsonObject projetos = data["projetos"].toObject();
    totalProjetosLabel->setText(QString::number(projetos["total"].toInt()));
    emAndamentoLabel->setText(QString::number(projetos["em_andamento"].toInt()));
    concluidosLabel->setText(QString::number(projetos["concluidos"].toInt()));
    valorTotalLabel->setText(QString("R$ %1").arg(projetos["valor_total"].toDouble(), 0, 'f', 0));

    QJsonObject clientes = data["clientes"].toObject();
    clientesAtivosLabel->setText(QString::number(clientes["ativos"].toInt()));
    colaboradoresLabel->setText(QString::number(data["colaboradores"].toObject()["ativos"].toInt()));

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
