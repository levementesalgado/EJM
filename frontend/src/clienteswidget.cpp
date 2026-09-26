#include "clienteswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

ClientesWidget::ClientesWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::clientesReceived, this, &ClientesWidget::onDataReceived);
}

void ClientesWidget::refresh()
{
    apiClient->getClientes();
}

void ClientesWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Cadastro de Clientes");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #000080; font-family: Tahoma;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *toolbar = new QHBoxLayout;
    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar clientes...");
    searchInput->setMaximumWidth(300);
    toolbar->addWidget(new QLabel("Filtro:"));
    toolbar->addWidget(searchInput);
    toolbar->addStretch();

    QPushButton *novoBtn = new QPushButton("Novo Cliente...");
    connect(novoBtn, &QPushButton::clicked, this, &ClientesWidget::onNovoCliente);
    toolbar->addWidget(novoBtn);
    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Razão Social", "CNPJ", "Telefone", "Email", "Projetos", "Ativos"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    table->setAlternatingRowColors(true);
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

void ClientesWidget::onDataReceived(const QJsonDocument &doc)
{
    if (doc.isArray()) {
        populateTable(doc.array());
    }
}

void ClientesWidget::onNovoCliente()
{
    QMessageBox::information(this, "Novo Cliente", "Formulário será implementado.");
}
