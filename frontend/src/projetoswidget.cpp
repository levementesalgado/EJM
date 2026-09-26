#include "projetoswidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QJsonArray>

ProjetosWidget::ProjetosWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::projetosReceived, this, &ProjetosWidget::onDataReceived);
    refresh();
}

void ProjetosWidget::refresh()
{
    apiClient->getProjetos();
}

void ProjetosWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Gestão de Projetos");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #2c3e50;");
    mainLayout->addWidget(title);

    QHBoxLayout *toolbar = new QHBoxLayout;

    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar projetos...");
    searchInput->setMaximumWidth(300);
    connect(searchInput, &QLineEdit::textChanged, this, &ProjetosWidget::onSearch);
    toolbar->addWidget(searchInput);

    statusFilter = new QComboBox;
    statusFilter->addItems({"Todos", "Pendente", "Aprovado", "Em Andamento", "Concluído", "Reprovado"});
    statusFilter->setMaximumWidth(150);
    connect(statusFilter, &QComboBox::currentTextChanged, this, &ProjetosWidget::onStatusFilter);
    toolbar->addWidget(statusFilter);

    toolbar->addStretch();

    QPushButton *novoBtn = new QPushButton("+ Novo Projeto");
    novoBtn->setStyleSheet("QPushButton { background: #3498db; color: white; padding: 8px 16px; border-radius: 4px; font-weight: bold; } QPushButton:hover { background: #2980b9; }");
    connect(novoBtn, &QPushButton::clicked, this, &ProjetosWidget::onNovoProjeto);
    toolbar->addWidget(novoBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(7);
    table->setHorizontalHeaderLabels({"ID", "Título", "Cliente", "Status", "Valor", "Áreas", "Ações"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setStyleSheet("QTableWidget { background: white; gridline-color: #ecf0f1; } QHeaderView::section { background: #34495e; color: white; padding: 8px; border: none; }");
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);

    QHBoxLayout *actions = new QHBoxLayout;
    aprovarBtn = new QPushButton("Aprovar");
    aprovarBtn->setStyleSheet("QPushButton { background: #27ae60; color: white; padding: 8px 16px; border-radius: 4px; } QPushButton:hover { background: #219a52; }");
    connect(aprovarBtn, &QPushButton::clicked, this, &ProjetosWidget::onAprovar);
    actions->addWidget(aprovarBtn);

    reprovarBtn = new QPushButton("Reprovar");
    reprovarBtn->setStyleSheet("QPushButton { background: #e74c3c; color: white; padding: 8px 16px; border-radius: 4px; } QPushButton:hover { background: #c0392b; }");
    connect(reprovarBtn, &QPushButton::clicked, this, &ProjetosWidget::onReprovar);
    actions->addWidget(reprovarBtn);

    iniciarBtn = new QPushButton("Iniciar");
    iniciarBtn->setStyleSheet("QPushButton { background: #f39c12; color: white; padding: 8px 16px; border-radius: 4px; } QPushButton:hover { background: #d68910; }");
    connect(iniciarBtn, &QPushButton::clicked, this, &ProjetosWidget::onIniciar);
    actions->addWidget(iniciarBtn);

    concluirBtn = new QPushButton("Concluir");
    concluirBtn->setStyleSheet("QPushButton { background: #8e44ad; color: white; padding: 8px 16px; border-radius: 4px; } QPushButton:hover { background: #7d3c98; }");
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
        table->setItem(i, 3, new QTableWidgetItem(p["status"].toString()));
        table->setItem(i, 4, new QTableWidgetItem(QString("R$ %1").arg(p["valor"].toDouble(), 0, 'f', 2)));

        QJsonArray areas = p["areas"].toArray();
        QStringList areaNames;
        for (const auto &a : areas) areaNames.append(a.toString());
        table->setItem(i, 5, new QTableWidgetItem(areaNames.join(", ")));

        table->setItem(i, 6, new QTableWidgetItem(QString::number(p["total_horas"].toInt()) + "h"));
    }

    table->resizeColumnsToContents();
}

void ProjetosWidget::onDataReceived(const QJsonObject &data)
{
    if (data.contains("projetos")) {
        populateTable(data["projetos"].toArray());
    }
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
    if (status != "pendente") { QMessageBox::warning(this, "Erro", "Só é possível aprovar projetos pendentes."); return; }
    apiClient->aprovarProjeto(id);
    refresh();
}

void ProjetosWidget::onReprovar()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione um projeto."); return; }
    int id = table->item(row, 0)->text().toInt();
    QString status = table->item(row, 3)->text();
    if (status != "pendente") { QMessageBox::warning(this, "Erro", "Só é possível reprovar projetos pendentes."); return; }
    apiClient->reprovarProjeto(id);
    refresh();
}

void ProjetosWidget::onIniciar()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione um projeto."); return; }
    int id = table->item(row, 0)->text().toInt();
    QString status = table->item(row, 3)->text();
    if (status != "aprovado") { QMessageBox::warning(this, "Erro", "Só é possível iniciar projetos aprovados."); return; }
    apiClient->iniciarProjeto(id);
    refresh();
}

void ProjetosWidget::onConcluir()
{
    int row = table->currentRow();
    if (row < 0) { QMessageBox::warning(this, "Erro", "Selecione um projeto."); return; }
    int id = table->item(row, 0)->text().toInt();
    QString status = table->item(row, 3)->text();
    if (status != "em_andamento") { QMessageBox::warning(this, "Erro", "Só é possível concluir projetos em andamento."); return; }
    apiClient->concluirProjeto(id);
    refresh();
}

void ProjetosWidget::onSearch(const QString &text)
{
    Q_UNUSED(text);
    refresh();
}

void ProjetosWidget::onStatusFilter(const QString &status)
{
    Q_UNUSED(status);
    refresh();
}
