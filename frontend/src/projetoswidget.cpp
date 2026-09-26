#include "projetoswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

ProjetosWidget::ProjetosWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::projetosReceived, this, &ProjetosWidget::onDataReceived);
    connect(statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProjetosWidget::onFilterChanged);
}

void ProjetosWidget::refresh()
{
    apiClient->getProjetos();
}

void ProjetosWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Gestão de Projetos");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #000080; font-family: Tahoma;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *toolbar = new QHBoxLayout;

    toolbar->addWidget(new QLabel("Filtro:"));
    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar projetos...");
    searchInput->setMaximumWidth(250);
    connect(searchInput, &QLineEdit::textChanged, this, &ProjetosWidget::onFilterChanged);
    toolbar->addWidget(searchInput);

    toolbar->addWidget(new QLabel("Status:"));
    statusFilter = new QComboBox;
    statusFilter->addItems({"Todos", "Pendente", "Aprovado", "Em Andamento", "Concluído", "Reprovado"});
    statusFilter->setMaximumWidth(130);
    toolbar->addWidget(statusFilter);

    toolbar->addStretch();

    QPushButton *novoBtn = new QPushButton("Novo Projeto...");
    connect(novoBtn, &QPushButton::clicked, this, &ProjetosWidget::onNovoProjeto);
    toolbar->addWidget(novoBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(7);
    table->setHorizontalHeaderLabels({"ID", "Título", "Cliente", "Status", "Valor", "Áreas", "Horas"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);

    QHBoxLayout *actions = new QHBoxLayout;
    aprovarBtn = new QPushButton("Aprovar");
    connect(aprovarBtn, &QPushButton::clicked, this, &ProjetosWidget::onAprovar);
    actions->addWidget(aprovarBtn);

    reprovarBtn = new QPushButton("Reprovar");
    connect(reprovarBtn, &QPushButton::clicked, this, &ProjetosWidget::onReprovar);
    actions->addWidget(reprovarBtn);

    iniciarBtn = new QPushButton("Iniciar");
    connect(iniciarBtn, &QPushButton::clicked, this, &ProjetosWidget::onIniciar);
    actions->addWidget(iniciarBtn);

    concluirBtn = new QPushButton("Concluir");
    connect(concluirBtn, &QPushButton::clicked, this, &ProjetosWidget::onConcluir);
    actions->addWidget(concluirBtn);

    actions->addStretch();
    mainLayout->addLayout(actions);
}

void ProjetosWidget::populateTable(const QJsonArray &projetos)
{
    table->setRowCount(projetos.size());

    for (int i = 0; i < projetos.size(); i++) {
        QJsonObject p = projetos[i].toObject();
        QJsonObject cliente = p["cliente"].toObject();

        table->setItem(i, 0, new QTableWidgetItem(QString::number(p["id"].toInt())));
        table->setItem(i, 1, new QTableWidgetItem(p["titulo"].toString()));
        table->setItem(i, 2, new QTableWidgetItem(cliente["razao_social"].toString()));
        table->setItem(i, 3, new QTableWidgetItem(formatSnakeCase(p["status"].toString())));
        table->setItem(i, 4, new QTableWidgetItem(QString("R$ %1").arg(p["valor"].toDouble(), 0, 'f', 2)));

        QJsonArray areas = p["areas"].toArray();
        QStringList areaNames;
        for (const auto &a : areas) areaNames.append(formatSnakeCase(a.toString()));
        table->setItem(i, 5, new QTableWidgetItem(areaNames.join(", ")));
        table->setItem(i, 6, new QTableWidgetItem(QString::number(p["total_horas"].toInt()) + "h"));
    }

    table->resizeColumnsToContents();
}

void ProjetosWidget::onDataReceived(const QJsonDocument &doc)
{
    if (doc.isArray()) {
        allProjetos = doc.array();
        applyFilter();
    }
}

void ProjetosWidget::onFilterChanged()
{
    applyFilter();
}

void ProjetosWidget::applyFilter()
{
    QString searchText = searchInput->text().toLower();
    QString statusText = statusFilter->currentText().toLower();
    if (statusText == "todos") statusText = "";

    QJsonArray filtered;
    for (const auto &item : allProjetos) {
        QJsonObject p = item.toObject();
        QJsonObject cliente = p["cliente"].toObject();

        bool matchStatus = statusText.isEmpty() || p["status"].toString().toLower() == statusText;
        bool matchSearch = searchText.isEmpty()
            || p["titulo"].toString().toLower().contains(searchText)
            || cliente["razao_social"].toString().toLower().contains(searchText);

        if (matchStatus && matchSearch)
            filtered.append(p);
    }

    populateTable(filtered);
}

void ProjetosWidget::onNovoProjeto()
{
    QMessageBox::information(this, "Novo Projeto", "Formulário de novo projeto será implementado.");
}

void ProjetosWidget::onAprovar()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione um projeto."); return; }
    int id = table->item(row, 0)->text().toInt();
    QString status = table->item(row, 3)->text();
    if (status != "Pendente") { QMessageBox::warning(this, "Erro", "Só é possível aprovar projetos pendentes."); return; }
    apiClient->aprovarProjeto(id);
}

void ProjetosWidget::onReprovar()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione um projeto."); return; }
    int id = table->item(row, 0)->text().toInt();
    QString status = table->item(row, 3)->text();
    if (status != "Pendente") { QMessageBox::warning(this, "Erro", "Só é possível reprovar projetos pendentes."); return; }
    apiClient->reprovarProjeto(id);
}

void ProjetosWidget::onIniciar()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione um projeto."); return; }
    int id = table->item(row, 0)->text().toInt();
    QString status = table->item(row, 3)->text();
    if (status != "Aprovado") { QMessageBox::warning(this, "Erro", "Só é possível iniciar projetos aprovados."); return; }
    apiClient->iniciarProjeto(id);
}

void ProjetosWidget::onConcluir()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione um projeto."); return; }
    int id = table->item(row, 0)->text().toInt();
    QString status = table->item(row, 3)->text();
    if (status != "Em Andamento") { QMessageBox::warning(this, "Erro", "Só é possível concluir projetos em andamento."); return; }
    apiClient->concluirProjeto(id);
}
