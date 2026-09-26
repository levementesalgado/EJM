#include "colaboradoreswidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>

ColaboradoresWidget::ColaboradoresWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::colaboradoresReceived, this, &ColaboradoresWidget::onDataReceived);
    refresh();
}

void ColaboradoresWidget::refresh()
{
    apiClient->getColaboradores();
}

void ColaboradoresWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Colaboradores");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #2c3e50;");
    mainLayout->addWidget(title);

    QHBoxLayout *toolbar = new QHBoxLayout;
    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar colaboradores...");
    searchInput->setMaximumWidth(300);
    toolbar->addWidget(searchInput);
    toolbar->addStretch();
    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(7);
    table->setHorizontalHeaderLabels({"Nome", "RA", "Curso", "Período", "Horas AACC", "Disponível", "Status"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setStyleSheet("QTableWidget { background: white; gridline-color: #ecf0f1; } QHeaderView::section { background: #9b59b6; color: white; padding: 8px; border: none; }");
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);
}

void ColaboradoresWidget::populateTable(const QJsonArray &colaboradores)
{
    table->setRowCount(colaboradores.size());

    for (int i = 0; i < colaboradores.size(); i++) {
        QJsonObject c = colaboradores[i].toObject();
        table->setItem(i, 0, new QTableWidgetItem(c["nome"].toString()));
        table->setItem(i, 1, new QTableWidgetItem(c["ra"].toString()));
        table->setItem(i, 2, new QTableWidgetItem(c["curso"].toString()));
        table->setItem(i, 3, new QTableWidgetItem(QString::number(c["periodo"].toInt())));
        table->setItem(i, 4, new QTableWidgetItem(QString::number(c["horas_aacc"].toInt()) + "h"));
        table->setItem(i, 5, new QTableWidgetItem(QString::number(c["horas_disponiveis"].toInt()) + "h"));
        table->setItem(i, 6, new QTableWidgetItem(c["lotado"].toBool() ? "Lotado" : "Disponível"));
    }

    table->resizeColumnsToContents();
}

void ColaboradoresWidget::onDataReceived(const QJsonObject &data)
{
    if (data.contains("colaboradores")) {
        populateTable(data["colaboradores"].toArray());
    } else {
        QJsonArray arr;
        arr.append(data);
        populateTable(arr);
    }
}
