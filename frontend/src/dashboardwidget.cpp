#include "dashboardwidget.h"
#include <QGridLayout>
#include <QFrame>
#include <QFont>
#include <QJsonArray>
#include <QJsonObject>

DashboardWidget::DashboardWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::dashboardReceived, this, &DashboardWidget::updateCards);
    refresh();
}

void DashboardWidget::refresh()
{
    apiClient->getDashboard();
}

void DashboardWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Dashboard");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #2c3e50; margin-bottom: 10px;");
    mainLayout->addWidget(title);

    QGridLayout *grid = new QGridLayout;
    grid->setSpacing(15);

    auto createCard = [](const QString &title, const QString &color, QLabel *&valueLabel) -> QFrame* {
        QFrame *card = new QFrame;
        card->setStyleSheet(QString("QFrame { background: white; border-left: 4px solid %1; border-radius: 8px; padding: 15px; }").arg(color));
        card->setMinimumHeight(100);
        QVBoxLayout *layout = new QVBoxLayout(card);

        QLabel *titleLabel = new QLabel(title);
        titleLabel->setStyleSheet("font-size: 12px; color: #7f8c8d; font-weight: bold;");
        layout->addWidget(titleLabel);

        valueLabel = new QLabel("0");
        valueLabel->setStyleSheet("font-size: 28px; font-weight: bold; color: #2c3e50;");
        layout->addWidget(valueLabel);

        return card;
    };

    grid->addWidget(createCard("Projetos Totais", "#3498db", projetosTotalLabel), 0, 0);
    grid->addWidget(createCard("Em Andamento", "#e67e22", projetosAndamentoLabel), 0, 1);
    grid->addWidget(createCard("Clientes", "#2ecc71", clientesLabel), 0, 2);
    grid->addWidget(createCard("Colaboradores", "#9b59b6", colaboradoresLabel), 1, 0);
    grid->addWidget(createCard("Saldo Financeiro", "#1abc9c", saldoLabel), 1, 1);
    grid->addWidget(createCard("Prospecções Ativas", "#e74c3c", prospeccoesLabel), 1, 2);

    mainLayout->addLayout(grid);
    mainLayout->addStretch();
}

void DashboardWidget::updateCards(const QJsonObject &data)
{
    QJsonObject projetos = data["projetos"].toObject();
    projetosTotalLabel->setText(QString::number(projetos["total"].toInt()));
    projetosAndamentoLabel->setText(QString::number(projetos["em_andamento"].toInt()));

    QJsonObject clientes = data["clientes"].toObject();
    clientesLabel->setText(QString::number(clientes["total"].toInt()));

    QJsonObject colaboradores = data["colaboradores"].toObject();
    colaboradoresLabel->setText(QString::number(colaboradores["total"].toInt()));

    QJsonObject financeiro = data["financeiro"].toObject();
    double saldo = financeiro["saldo"].toDouble();
    saldoLabel->setText(QString("R$ %1").arg(saldo, 0, 'f', 2));

    QJsonObject prospeccoes = data["prospeccoes"].toObject();
    prospeccoesLabel->setText(QString::number(prospeccoes["ativas"].toInt()));
}
