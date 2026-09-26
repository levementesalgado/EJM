#include "prospeccaowidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QJsonArray>

ProspeccaoWidget::ProspeccaoWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::prospeccoesReceived, this, &ProspeccaoWidget::onDataReceived);
    refresh();
}

void ProspeccaoWidget::refresh()
{
    apiClient->getProspeccoes();
}

void ProspeccaoWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Prospecção de Clientes");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #2c3e50;");
    mainLayout->addWidget(title);

    QHBoxLayout *toolbar = new QHBoxLayout;

    statusFilter = new QComboBox;
    statusFilter->addItems({"Todas", "Pendente", "Analisando", "Convertido", "Perdido"});
    statusFilter->setMaximumWidth(150);
    toolbar->addWidget(statusFilter);

    toolbar->addStretch();

    QPushButton *analisarBtn = new QPushButton("Analisar (ML)");
    analisarBtn->setStyleSheet("QPushButton { background: #e74c3c; color: white; padding: 8px 16px; border-radius: 4px; font-weight: bold; } QPushButton:hover { background: #c0392b; }");
    connect(analisarBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onAnalisar);
    toolbar->addWidget(analisarBtn);

    QPushButton *converterBtn = new QPushButton("Converter");
    converterBtn->setStyleSheet("QPushButton { background: #27ae60; color: white; padding: 8px 16px; border-radius: 4px; } QPushButton:hover { background: #219a52; }");
    connect(converterBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onConverter);
    toolbar->addWidget(converterBtn);

    QPushButton *perderBtn = new QPushButton("Marcar Perdida");
    perderBtn->setStyleSheet("QPushButton { background: #95a5a6; color: white; padding: 8px 16px; border-radius: 4px; } QPushButton:hover { background: #7f8c8d; }");
    connect(perderBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onPerder);
    toolbar->addWidget(perderBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"ID", "Cliente", "Status", "Tags", "Criado em"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setStyleSheet("QTableWidget { background: white; gridline-color: #ecf0f1; } QHeaderView::section { background: #e74c3c; color: white; padding: 8px; border: none; }");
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
        table->setItem(i, 2, new QTableWidgetItem(p["status"].toString()));
        table->setItem(i, 3, new QTableWidgetItem(p["tags"].toString()));
        table->setItem(i, 4, new QTableWidgetItem(p["created_at"].toString().left(10)));
    }

    table->resizeColumnsToContents();
}

void ProspeccaoWidget::onDataReceived(const QJsonObject &data)
{
    if (data.contains("prospeccoes")) {
        populateTable(data["prospeccoes"].toArray());
    } else {
        QJsonArray arr;
        arr.append(data);
        populateTable(arr);
    }
}

void ProspeccaoWidget::onAnalisar()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione uma prospecção."); return; }
    int id = table->item(row, 0)->text().toInt();
    apiClient->analisarProspeccao(id);
    QMessageBox::information(this, "Análise", "Análise ML iniciada para a prospecção #" + QString::number(id));
    refresh();
}

void ProspeccaoWidget::onConverter()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione uma prospecção."); return; }
    int id = table->item(row, 0)->text().toInt();
    apiClient->converterProspeccao(id);
    QMessageBox::information(this, "Conversão", "Prospecção #" + QString::number(id) + " convertida em cliente!");
    refresh();
}

void ProspeccaoWidget::onPerder()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione uma prospecção."); return; }
    int id = table->item(row, 0)->text().toInt();
    apiClient->perderProspeccao(id);
    QMessageBox::information(this, "Perdida", "Prospecção #" + QString::number(id) + " marcada como perdida.");
    refresh();
}
