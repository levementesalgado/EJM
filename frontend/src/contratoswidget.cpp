#include "contratoswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QPlainTextEdit>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

namespace {
constexpr int ColProjeto = 0;
constexpr int ColCliente = 1;
constexpr int ColStatus = 2;
constexpr int ColValor = 3;
constexpr int ColInicio = 4;
constexpr int ColFim = 5;

const QStringList STATUS = {"rascunho", "ativo", "finalizado", "cancelado"};
} // namespace

ContratosWidget::ContratosWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
    , carregando(false)
    , podeGerenciar(false)
{
    setupUI();
    connect(apiClient, &ApiClient::contratosReceived, this, &ContratosWidget::onDataReceived);
    connect(apiClient, &ApiClient::contratoCreated, this, &ContratosWidget::onContratoCreated);
    connect(apiClient, &ApiClient::registroAtualizado, this, &ContratosWidget::onRegistroAtualizado);
    connect(apiClient, &ApiClient::projetosReceived, this, &ContratosWidget::onProjetosReceived);
    connect(searchInput, &QLineEdit::textChanged, this, &ContratosWidget::onFilterChanged);
    connect(statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ContratosWidget::onFilterChanged);
    connect(table, &QTableWidget::itemChanged, this, &ContratosWidget::onItemChanged);
}

void ContratosWidget::refresh()
{
    apiClient->getContratos();
    // Necessário para o seletor de projeto no diálogo de novo contrato.
    apiClient->getProjetos();
}

void ContratosWidget::definirPermissaoGerenciar(bool permitido)
{
    podeGerenciar = permitido;
    novoBtn->setEnabled(permitido);
    if (!permitido)
        novoBtn->setToolTip("Seu cargo não permite criar ou alterar contratos.");
    table->setEditTriggers(permitido
        ? QAbstractItemView::DoubleClicked
        : QAbstractItemView::NoEditTriggers);
}

void ContratosWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Contratos");
    title->setStyleSheet("font-size: 20px; font-weight: 700; color: #0F172A;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *toolbar = new QHBoxLayout;
    toolbar->addWidget(new QLabel("Filtro:"));
    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar por projeto ou cliente...");
    searchInput->setMaximumWidth(280);
    toolbar->addWidget(searchInput);

    toolbar->addWidget(new QLabel("Status:"));
    statusFilter = new QComboBox;
    statusFilter->addItem("Todos", "");
    for (const QString &status : STATUS)
        statusFilter->addItem(formatSnakeCase(status), status);
    statusFilter->setMaximumWidth(150);
    toolbar->addWidget(statusFilter);
    toolbar->addStretch();

    novoBtn = new QPushButton("Novo Contrato...");
    connect(novoBtn, &QPushButton::clicked, this, &ContratosWidget::onNovoContrato);
    toolbar->addWidget(novoBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Projeto", "Cliente", "Status", "Valor", "Início", "Fim"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::DoubleClicked);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);

    QLabel *nota = new QLabel("Clique duas vezes em Status ou Valor para editar. "
                              "As demais colunas são derivadas do projeto.");
    nota->setStyleSheet("color: #64748B; font-size: 10px;");
    mainLayout->addWidget(nota);
}

void ContratosWidget::populateTable(const QJsonArray &contratos)
{
    carregando = true;
    table->setRowCount(contratos.size());

    for (int i = 0; i < contratos.size(); i++) {
        const QJsonObject c = contratos[i].toObject();

        auto *itemProjeto = new QTableWidgetItem(c["projeto_titulo"].toString());
        itemProjeto->setData(Qt::UserRole, c["id"].toInt());
        itemProjeto->setFlags(itemProjeto->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColProjeto, itemProjeto);

        auto *itemCliente = new QTableWidgetItem(c["cliente"].toString());
        itemCliente->setFlags(itemCliente->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColCliente, itemCliente);

        auto *itemStatus = new QTableWidgetItem(formatSnakeCase(c["status"].toString()));
        itemStatus->setData(Qt::UserRole, c["status"].toString());
        table->setItem(i, ColStatus, itemStatus);

        table->setItem(i, ColValor, new QTableWidgetItem(formatarMoeda(c["valor"].toDouble())));

        auto *itemInicio = new QTableWidgetItem(formatarData(c["periodo_inicio"].toString()));
        auto *itemFim = new QTableWidgetItem(formatarData(c["periodo_fim"].toString()));
        itemInicio->setFlags(itemInicio->flags() & ~Qt::ItemIsEditable);
        itemFim->setFlags(itemFim->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColInicio, itemInicio);
        table->setItem(i, ColFim, itemFim);
    }

    table->resizeColumnsToContents();
    carregando = false;
}

void ContratosWidget::applyFilter()
{
    const QString termo = searchInput->text().trimmed().toLower();
    const QString status = statusFilter->currentData().toString();

    QJsonArray filtrados;
    for (const auto &item : allContratos) {
        const QJsonObject c = item.toObject();
        const bool matchStatus = status.isEmpty() || c["status"].toString() == status;
        const QString alvo = (c["projeto_titulo"].toString() + " " + c["cliente"].toString()).toLower();

        if (matchStatus && (termo.isEmpty() || alvo.contains(termo)))
            filtrados.append(c);
    }

    populateTable(filtrados);
}

void ContratosWidget::onDataReceived(const QJsonDocument &doc)
{
    if (!doc.isArray())
        return;

    allContratos = doc.array();
    applyFilter();
}

void ContratosWidget::onProjetosReceived(const QJsonDocument &doc)
{
    if (doc.isArray())
        allProjetos = doc.array();
}

void ContratosWidget::onFilterChanged()
{
    applyFilter();
}

void ContratosWidget::onContratoCreated(const QJsonObject &data)
{
    QMessageBox::information(this, "Contrato criado",
                             QString("Contrato do projeto \"%1\" criado com status %2.")
                                 .arg(data["projeto_titulo"].toString(),
                                      formatSnakeCase(data["status"].toString())));
    refresh();
}

void ContratosWidget::onRegistroAtualizado(const QString &recurso)
{
    if (recurso == "contratos")
        refresh();
}

void ContratosWidget::onItemChanged(QTableWidgetItem *item)
{
    if (carregando || !item || !podeGerenciar)
        return;

    if (item->column() != ColStatus && item->column() != ColValor)
        return;

    QTableWidgetItem *itemProjeto = table->item(item->row(), ColProjeto);
    if (!itemProjeto)
        return;

    const int id = itemProjeto->data(Qt::UserRole).toInt();
    if (id <= 0)
        return;

    QJsonObject campos;
    if (item->column() == ColStatus) {
        const QString status = item->text().trimmed().toLower();
        if (!STATUS.contains(status)) {
            QMessageBox::warning(this, "Status inválido",
                                 "Use um dos status: rascunho, ativo, finalizado ou cancelado.");
            refresh();
            return;
        }
        campos["status"] = status;
    } else {
        const QString numero = item->text().remove("R$").remove('.').replace(',', '.').trimmed();
        bool ok = false;
        const double valor = numero.toDouble(&ok);
        if (!ok || valor <= 0) {
            QMessageBox::warning(this, "Valor inválido", "Informe um valor numérico maior que zero.");
            refresh();
            return;
        }
        campos["valor"] = valor;
    }

    QJsonObject corpo;
    corpo["contrato"] = campos;
    apiClient->atualizarRegistro("contratos/" + QString::number(id), corpo);
}

void ContratosWidget::onNovoContrato()
{
    abrirDialogoNovoContrato();
}

void ContratosWidget::abrirDialogoNovoContrato()
{
    if (!podeGerenciar)
        return;

    if (allProjetos.isEmpty()) {
        QMessageBox::information(this, "Projetos não carregados",
                                 "Aguarde o carregamento dos projetos (tela Projetos) e tente novamente.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Novo Contrato");
    dialog.setMinimumWidth(480);

    QFormLayout *layout = new QFormLayout(&dialog);

    QComboBox *projeto = new QComboBox;
    for (const auto &item : allProjetos) {
        const QJsonObject p = item.toObject();
        projeto->addItem(p["titulo"].toString(), p["id"].toInt());
    }

    QDoubleSpinBox *valor = new QDoubleSpinBox;
    valor->setRange(0, 10000000);
    valor->setDecimals(2);
    valor->setPrefix("R$ ");

    QComboBox *status = new QComboBox;
    for (const QString &s : STATUS)
        status->addItem(formatSnakeCase(s), s);

    QDateEdit *inicio = new QDateEdit(QDate::currentDate());
    inicio->setCalendarPopup(true);
    inicio->setDisplayFormat("dd/MM/yyyy");

    QDateEdit *fim = new QDateEdit(QDate::currentDate().addDays(90));
    fim->setCalendarPopup(true);
    fim->setDisplayFormat("dd/MM/yyyy");

    QPlainTextEdit *clausulas = new QPlainTextEdit;
    clausulas->setPlaceholderText("Resumo das cláusulas (opcional)");
    clausulas->setMaximumHeight(90);

    layout->addRow("Projeto *:", projeto);
    layout->addRow("Valor:", valor);
    layout->addRow("Status:", status);
    layout->addRow("Início:", inicio);
    layout->addRow("Fim:", fim);
    layout->addRow("Cláusulas:", clausulas);

    QDialogButtonBox *botoes = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(botoes, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(botoes);

    if (dialog.exec() != QDialog::Accepted)
        return;

    if (projeto->currentData().toInt() <= 0)
        return;

    if (fim->date() < inicio->date()) {
        QMessageBox::warning(this, "Período inválido", "A data final deve ser posterior à inicial.");
        return;
    }

    QJsonObject dados;
    dados["projeto_id"] = projeto->currentData().toInt();
    dados["valor"] = valor->value();
    dados["status"] = status->currentData().toString();
    dados["periodo_inicio"] = inicio->date().toString(Qt::ISODate);
    dados["periodo_fim"] = fim->date().toString(Qt::ISODate);
    dados["clausulas"] = clausulas->toPlainText().trimmed();

    apiClient->criarContrato(dados);
}
