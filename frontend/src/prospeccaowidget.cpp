#include "prospeccaowidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

ProspeccaoWidget::ProspeccaoWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::prospeccoesReceived, this, &ProspeccaoWidget::onDataReceived);
}

void ProspeccaoWidget::refresh()
{
    apiClient->getProspeccoes();
}

void ProspeccaoWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Prospecção de Clientes");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #000080; font-family: Tahoma;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *toolbar = new QHBoxLayout;
    toolbar->addWidget(new QLabel("Status:"));
    statusFilter = new QComboBox;
    statusFilter->addItems({"Todas", "Pendente", "Analisando", "Convertido", "Perdido"});
    statusFilter->setMaximumWidth(130);
    toolbar->addWidget(statusFilter);
    toolbar->addStretch();

    QPushButton *analisarBtn = new QPushButton("Analisar (ML)");
    connect(analisarBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onAnalisar);
    toolbar->addWidget(analisarBtn);

    QPushButton *converterBtn = new QPushButton("Converter em Projeto");
    connect(converterBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onConverter);
    toolbar->addWidget(converterBtn);

    QPushButton *perderBtn = new QPushButton("Marcar como Perdida");
    connect(perderBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onPerder);
    toolbar->addWidget(perderBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"ID", "Cliente", "Status", "Tags", "Criado em"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);
}

void ProspeccaoWidget::populateTable(const QJsonArray &prospeccoes)
{
    table->setRowCount(prospeccoes.size());
    for (int i = 0; i < prospeccoes.size(); i++) {
        QJsonObject p = prospeccoes[i].toObject();
        QJsonObject cliente = p["cliente"].toObject();
        table->setItem(i, 0, new QTableWidgetItem(QString::number(p["id"].toInt())));
        table->setItem(i, 1, new QTableWidgetItem(cliente["razao_social"].toString()));
        table->setItem(i, 2, new QTableWidgetItem(formatSnakeCase(p["status"].toString())));
        table->setItem(i, 3, new QTableWidgetItem(p["tags"].toString()));
        table->setItem(i, 4, new QTableWidgetItem(p["created_at"].toString().left(10)));
    }
    table->resizeColumnsToContents();
}

void ProspeccaoWidget::onDataReceived(const QJsonDocument &doc)
{
    if (doc.isArray()) {
        populateTable(doc.array());
    }
}

void ProspeccaoWidget::onAnalisar()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione uma prospecção."); return; }
    int id = table->item(row, 0)->text().toInt();
    apiClient->analisarProspeccao(id);
}

void ProspeccaoWidget::onConverter()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione uma prospecção."); return; }
    int id = table->item(row, 0)->text().toInt();
    apiClient->converterProspeccao(id);
}

void ProspeccaoWidget::onPerder()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione uma prospecção."); return; }
    int id = table->item(row, 0)->text().toInt();
    apiClient->perderProspeccao(id);
}
