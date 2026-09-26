#include "colaboradoreswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

ColaboradoresWidget::ColaboradoresWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::colaboradoresReceived, this, &ColaboradoresWidget::onDataReceived);
}

void ColaboradoresWidget::refresh()
{
    apiClient->getColaboradores();
}

void ColaboradoresWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Cadastro de Colaboradores");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #000080; font-family: Tahoma;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *toolbar = new QHBoxLayout;
    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar colaboradores...");
    searchInput->setMaximumWidth(300);
    toolbar->addWidget(new QLabel("Filtro:"));
    toolbar->addWidget(searchInput);
    toolbar->addStretch();
    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(7);
    table->setHorizontalHeaderLabels({"Nome", "RA", "Curso", "Período", "Horas AACC", "Disponível", "Projetos"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    table->setAlternatingRowColors(true);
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
        table->setItem(i, 2, new QTableWidgetItem(formatSnakeCase(c["curso"].toString())));
        table->setItem(i, 3, new QTableWidgetItem(QString::number(c["periodo"].toInt())));
        table->setItem(i, 4, new QTableWidgetItem(QString::number(c["horas_aacc"].toInt()) + "h"));
        table->setItem(i, 5, new QTableWidgetItem(QString::number(c["horas_disponiveis"].toInt()) + "h"));
        table->setItem(i, 6, new QTableWidgetItem(QString::number(c["projetos_count"].toInt())));
    }
    table->resizeColumnsToContents();
}

void ColaboradoresWidget::onDataReceived(const QJsonDocument &doc)
{
    if (doc.isArray()) {
        populateTable(doc.array());
    }
}
