#include "clienteswidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QJsonArray>

ClientesWidget::ClientesWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::clientesReceived, this, &ClientesWidget::onDataReceived);
    refresh();
}

void ClientesWidget::refresh()
{
    apiClient->getClientes();
}

void ClientesWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Clientes");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #2c3e50;");
    mainLayout->addWidget(title);

    QHBoxLayout *toolbar = new QHBoxLayout;

    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar clientes...");
    searchInput->setMaximumWidth(300);
    toolbar->addWidget(searchInput);

    toolbar->addStretch();

    QPushButton *novoBtn = new QPushButton("+ Novo Cliente");
    novoBtn->setStyleSheet("QPushButton { background: #27ae60; color: white; padding: 8px 16px; border-radius: 4px; font-weight: bold; } QPushButton:hover { background: #219a52; }");
    connect(novoBtn, &QPushButton::clicked, this, &ClientesWidget::onNovoCliente);
    toolbar->addWidget(novoBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Razão Social", "CNPJ", "Telefone", "Email", "Projetos", "Projetos Ativos"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setStyleSheet("QTableWidget { background: white; gridline-color: #ecf0f1; } QHeaderView::section { background: #27ae60; color: white; padding: 8px; border: none; }");
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);
}

void ClientesWidget::populateTable(const QJsonArray &clientes)
{
    table->setRowCount(clientes.size());

    for (int i = 0; i < clientes.size(); i++) {
        QJsonObject c = clientes[i].toObject();
        table->setItem(i, 0, new QTableWidgetItem(c["razao_social"].toString()));
        table->setItem(i, 1, new QTableWidgetItem(c["cnpj"].toString()));
        table->setItem(i, 2, new QTableWidgetItem(c["telefone"].toString()));
        table->setItem(i, 3, new QTableWidgetItem(c["email"].toString()));
        table->setItem(i, 4, new QTableWidgetItem(QString::number(c["total_projetos"].toInt())));
        table->setItem(i, 5, new QTableWidgetItem(QString::number(c["projetos_ativos"].toInt())));
    }

    table->resizeColumnsToContents();
}

void ClientesWidget::onDataReceived(const QJsonObject &data)
{
    if (data.contains("clientes")) {
        populateTable(data["clientes"].toArray());
    } else {
        QJsonArray arr;
        arr.append(data);
        populateTable(arr);
    }
}

void ClientesWidget::onNovoCliente()
{
    QMessageBox::information(this, "Novo Cliente", "Formulário de novo cliente será implementado.");
}
