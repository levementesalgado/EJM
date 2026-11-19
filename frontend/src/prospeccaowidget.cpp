#include "prospeccaowidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

namespace {
constexpr int ColId = 0;
constexpr int ColCliente = 1;
constexpr int ColStatus = 2;
constexpr int ColTags = 3;
constexpr int ColPeriodo = 4;
constexpr int ColCriado = 5;
} // namespace

ProspeccaoWidget::ProspeccaoWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::prospeccoesReceived, this, &ProspeccaoWidget::onDataReceived);
    connect(statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProspeccaoWidget::onFilterChanged);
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
    statusFilter->addItem("Todas", "");
    statusFilter->addItem("Pendente", "pendente");
    statusFilter->addItem("Analisando", "analisando");
    statusFilter->addItem("Convertido", "convertido");
    statusFilter->addItem("Perdido", "perdido");
    statusFilter->setMaximumWidth(150);
    toolbar->addWidget(statusFilter);
    toolbar->addStretch();

    QPushButton *analisarBtn = new QPushButton("Analisar (tags)");
    connect(analisarBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onAnalisar);
    toolbar->addWidget(analisarBtn);

    QPushButton *converterBtn = new QPushButton("Marcar como Convertida");
    connect(converterBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onConverter);
    toolbar->addWidget(converterBtn);

    QPushButton *perderBtn = new QPushButton("Marcar como Perdida");
    connect(perderBtn, &QPushButton::clicked, this, &ProspeccaoWidget::onPerder);
    toolbar->addWidget(perderBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"ID", "Cliente", "Status", "Tags", "Período", "Criado em"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);

    QLabel *nota = new QLabel("A análise de tags usa o serviço Rust (palavras-chave). "
                              "Rastreamento de notícias ainda não está implementado.");
    nota->setWordWrap(true);
    nota->setStyleSheet("color: #666; font-size: 10px; font-family: Tahoma;");
    mainLayout->addWidget(nota);
}

void ProspeccaoWidget::populateTable(const QJsonArray &prospeccoes)
{
    table->setRowCount(prospeccoes.size());
    for (int i = 0; i < prospeccoes.size(); i++) {
        QJsonObject p = prospeccoes[i].toObject();
        QJsonObject cliente = p["cliente"].toObject();

        auto *itemId = new QTableWidgetItem(QString::number(p["id"].toInt()));
        itemId->setData(Qt::UserRole, p["id"].toInt());
        table->setItem(i, ColId, itemId);
        table->setItem(i, ColCliente, new QTableWidgetItem(cliente["razao_social"].toString()));
        table->setItem(i, ColStatus, new QTableWidgetItem(formatSnakeCase(p["status"].toString())));
        table->setItem(i, ColTags, new QTableWidgetItem(p["tags"].toString()));
        table->setItem(i, ColPeriodo, new QTableWidgetItem(p["periodo_contrato"].toString()));
        table->setItem(i, ColCriado, new QTableWidgetItem(p["created_at"].toString().left(10)));
    }
    table->resizeColumnsToContents();
}

void ProspeccaoWidget::applyFilter()
{
    const QString status = statusFilter->currentData().toString();

    QJsonArray filtradas;
    for (const auto &item : allProspeccoes) {
        const QJsonObject p = item.toObject();
        if (status.isEmpty() || p["status"].toString() == status)
            filtradas.append(p);
    }

    populateTable(filtradas);
}

void ProspeccaoWidget::onDataReceived(const QJsonDocument &doc)
{
    if (!doc.isArray())
        return;

    allProspeccoes = doc.array();
    applyFilter();
}

void ProspeccaoWidget::onFilterChanged()
{
    applyFilter();
}

int ProspeccaoWidget::idSelecionado() const
{
    const int row = table->currentRow();
    if (row < 0)
        return -1;

    QTableWidgetItem *itemId = table->item(row, ColId);
    return itemId ? itemId->data(Qt::UserRole).toInt() : -1;
}

void ProspeccaoWidget::onAnalisar()
{
    const int id = idSelecionado();
    if (id < 0) {
        QMessageBox::warning(this, "Erro", "Selecione uma prospecção.");
        return;
    }
    apiClient->analisarProspeccao(id);
}

void ProspeccaoWidget::onConverter()
{
    const int id = idSelecionado();
    if (id < 0) {
        QMessageBox::warning(this, "Erro", "Selecione uma prospecção.");
        return;
    }
    apiClient->converterProspeccao(id);
}

void ProspeccaoWidget::onPerder()
{
    const int id = idSelecionado();
    if (id < 0) {
        QMessageBox::warning(this, "Erro", "Selecione uma prospecção.");
        return;
    }
    apiClient->perderProspeccao(id);
}
