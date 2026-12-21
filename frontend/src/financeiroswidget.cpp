#include "financeiroswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

namespace {
constexpr int ColData = 0;
constexpr int ColDescricao = 1;
constexpr int ColTipo = 2;
constexpr int ColCategoria = 3;
constexpr int ColProjeto = 4;
constexpr int ColValor = 5;

const QStringList TIPOS = {"entrada", "saida", "despesa", "infraestrutura", "evento"};

QColor corDoTipo(const QString &tipo)
{
    return tipo == "entrada" ? QColor(0, 120, 0) : QColor(180, 0, 0);
}
} // namespace

FinanceirosWidget::FinanceirosWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
    , carregando(false)
    , podeGerenciar(false)
{
    setupUI();
    connect(apiClient, &ApiClient::financeirosReceived, this, &FinanceirosWidget::onDataReceived);
    connect(apiClient, &ApiClient::financeiroCreated, this, &FinanceirosWidget::onFinanceiroCreated);
    connect(apiClient, &ApiClient::registroAtualizado, this, &FinanceirosWidget::onRegistroAtualizado);
    connect(apiClient, &ApiClient::projetosReceived, this, &FinanceirosWidget::onProjetosReceived);
    connect(searchInput, &QLineEdit::textChanged, this, &FinanceirosWidget::onFilterChanged);
    connect(tipoFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &FinanceirosWidget::onFilterChanged);
    connect(table, &QTableWidget::itemChanged, this, &FinanceirosWidget::onItemChanged);
}

void FinanceirosWidget::refresh()
{
    apiClient->getFinanceiros();
    // Necessário para o seletor de projeto no diálogo de novo lançamento.
    apiClient->getProjetos();
}

void FinanceirosWidget::definirPermissaoGerenciar(bool permitido)
{
    podeGerenciar = permitido;
    novoBtn->setEnabled(permitido);
    if (!permitido)
        novoBtn->setToolTip("Seu cargo não permite lançar ou alterar movimentações.");
    table->setEditTriggers(permitido
        ? QAbstractItemView::DoubleClicked
        : QAbstractItemView::NoEditTriggers);
}

void FinanceirosWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Financeiro");
    title->setStyleSheet("font-size: 20px; font-weight: 700; color: #0F172A;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    resumoLabel = new QLabel("Entradas: R$ 0,00   Saídas: R$ 0,00   Saldo: R$ 0,00   0 lançamento(s)");
    resumoLabel->setStyleSheet("font-size: 12px; font-weight: 600; padding: 8px 12px; "
                               "background: #EFF6FF; border: 1px solid #BFDBFE; border-radius: 8px; color: #1E3A8A;");
    mainLayout->addWidget(resumoLabel);

    QHBoxLayout *toolbar = new QHBoxLayout;
    toolbar->addWidget(new QLabel("Filtro:"));
    searchInput = new QLineEdit;
    searchInput->setPlaceholderText("Buscar por descrição ou categoria...");
    searchInput->setMaximumWidth(280);
    toolbar->addWidget(searchInput);

    toolbar->addWidget(new QLabel("Tipo:"));
    tipoFilter = new QComboBox;
    tipoFilter->addItem("Todos", "");
    for (const QString &tipo : TIPOS)
        tipoFilter->addItem(formatSnakeCase(tipo), tipo);
    tipoFilter->setMaximumWidth(150);
    toolbar->addWidget(tipoFilter);
    toolbar->addStretch();

    novoBtn = new QPushButton("Novo Lançamento...");
    connect(novoBtn, &QPushButton::clicked, this, &FinanceirosWidget::onNovoLancamento);
    toolbar->addWidget(novoBtn);

    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Data", "Descrição", "Tipo", "Categoria", "Projeto", "Valor"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::DoubleClicked);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);

    QLabel *nota = new QLabel("Clique duas vezes em Descrição, Categoria, Tipo ou Valor para editar.");
    nota->setStyleSheet("color: #64748B; font-size: 10px;");
    mainLayout->addWidget(nota);
}

void FinanceirosWidget::populateTable(const QJsonArray &financeiros)
{
    carregando = true;
    table->setRowCount(financeiros.size());

    for (int i = 0; i < financeiros.size(); i++) {
        const QJsonObject f = financeiros[i].toObject();
        const QString tipo = f["tipo"].toString();

        auto *itemData = new QTableWidgetItem(formatarData(f["data"].toString()));
        itemData->setData(Qt::UserRole, f["id"].toInt());
        itemData->setFlags(itemData->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColData, itemData);

        table->setItem(i, ColDescricao, new QTableWidgetItem(f["descricao"].toString()));

        auto *itemTipo = new QTableWidgetItem(formatSnakeCase(tipo));
        itemTipo->setData(Qt::UserRole, tipo);
        itemTipo->setForeground(QBrush(corDoTipo(tipo)));
        table->setItem(i, ColTipo, itemTipo);

        table->setItem(i, ColCategoria, new QTableWidgetItem(f["categoria"].toString()));

        const QString projeto = f["projeto_titulo"].toString();
        auto *itemProjeto = new QTableWidgetItem(projeto.isEmpty() ? "(sem projeto)" : projeto);
        itemProjeto->setFlags(itemProjeto->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColProjeto, itemProjeto);

        auto *itemValor = new QTableWidgetItem(formatarMoeda(f["valor"].toDouble()));
        itemValor->setForeground(QBrush(corDoTipo(tipo)));
        table->setItem(i, ColValor, itemValor);
    }

    table->resizeColumnsToContents();
    carregando = false;
}

void FinanceirosWidget::atualizarResumo(const QJsonObject &dados)
{
    resumo = dados;
    resumoLabel->setText(QString("Entradas: %1   Saídas: %2   Saldo: %3   %4 lançamento(s)")
                             .arg(formatarMoeda(dados["entradas"].toDouble()),
                                  formatarMoeda(dados["saidas"].toDouble()),
                                  formatarMoeda(dados["saldo"].toDouble()))
                             .arg(dados["total_transacoes"].toInt()));
}

void FinanceirosWidget::applyFilter()
{
    const QString termo = searchInput->text().trimmed().toLower();
    const QString tipo = tipoFilter->currentData().toString();

    QJsonArray filtrados;
    for (const auto &item : allFinanceiros) {
        const QJsonObject f = item.toObject();
        const bool matchTipo = tipo.isEmpty() || f["tipo"].toString() == tipo;
        const QString alvo = (f["descricao"].toString() + " " + f["categoria"].toString() +
                              " " + f["projeto_titulo"].toString()).toLower();

        if (matchTipo && (termo.isEmpty() || alvo.contains(termo)))
            filtrados.append(f);
    }

    populateTable(filtrados);
}

void FinanceirosWidget::onDataReceived(const QJsonObject &data)
{
    allFinanceiros = data["financeiros"].toArray();
    atualizarResumo(data["resumo"].toObject());
    applyFilter();
}

void FinanceirosWidget::onProjetosReceived(const QJsonDocument &doc)
{
    if (doc.isArray())
        allProjetos = doc.array();
}

void FinanceirosWidget::onFilterChanged()
{
    applyFilter();
}

void FinanceirosWidget::onFinanceiroCreated(const QJsonObject &data)
{
    QMessageBox::information(this, "Lançamento criado",
                             QString("Lançamento \"%1\" registrado.").arg(data["descricao"].toString()));
    refresh();
}

void FinanceirosWidget::onRegistroAtualizado(const QString &recurso)
{
    if (recurso == "financeiros")
        refresh();
}

void FinanceirosWidget::onItemChanged(QTableWidgetItem *item)
{
    if (carregando || !item || !podeGerenciar)
        return;

    if (item->column() != ColDescricao && item->column() != ColTipo &&
        item->column() != ColCategoria && item->column() != ColValor)
        return;

    QTableWidgetItem *itemData = table->item(item->row(), ColData);
    if (!itemData)
        return;

    const int id = itemData->data(Qt::UserRole).toInt();
    if (id <= 0)
        return;

    QJsonObject campos;
    if (item->column() == ColValor) {
        const QString numero = item->text().remove("R$").remove('.').replace(',', '.').trimmed();
        bool ok = false;
        const double valor = numero.toDouble(&ok);
        if (!ok || valor <= 0) {
            QMessageBox::warning(this, "Valor inválido", "Informe um valor numérico maior que zero.");
            refresh();
            return;
        }
        campos["valor"] = valor;
    } else if (item->column() == ColTipo) {
        const QString tipo = item->text().trimmed().toLower();
        if (!TIPOS.contains(tipo)) {
            QMessageBox::warning(this, "Tipo inválido",
                                 "Use um dos tipos: entrada, saida, despesa, infraestrutura ou evento.");
            refresh();
            return;
        }
        campos["tipo"] = tipo;
    } else if (item->column() == ColDescricao) {
        campos["descricao"] = item->text().trimmed();
    } else {
        campos["categoria"] = item->text().trimmed();
    }

    QJsonObject corpo;
    corpo["financeiro"] = campos;
    apiClient->atualizarRegistro("financeiros/" + QString::number(id), corpo);
}

void FinanceirosWidget::onNovoLancamento()
{
    abrirDialogoNovoLancamento();
}

void FinanceirosWidget::abrirDialogoNovoLancamento()
{
    if (!podeGerenciar)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Novo Lançamento");
    dialog.setMinimumWidth(460);

    QFormLayout *layout = new QFormLayout(&dialog);

    QComboBox *tipo = new QComboBox;
    for (const QString &t : TIPOS)
        tipo->addItem(formatSnakeCase(t), t);

    QDoubleSpinBox *valor = new QDoubleSpinBox;
    valor->setRange(0, 10000000);
    valor->setDecimals(2);
    valor->setPrefix("R$ ");

    QDateEdit *data = new QDateEdit(QDate::currentDate());
    data->setCalendarPopup(true);
    data->setDisplayFormat("dd/MM/yyyy");

    QLineEdit *descricao = new QLineEdit;
    descricao->setPlaceholderText("Ex.: primeira parcela do projeto X");

    QLineEdit *categoria = new QLineEdit;
    categoria->setPlaceholderText("Ex.: Material, Transporte, Infraestrutura");

    QComboBox *projeto = new QComboBox;
    projeto->addItem("(sem projeto)", 0);
    for (const auto &item : allProjetos) {
        const QJsonObject p = item.toObject();
        projeto->addItem(p["titulo"].toString(), p["id"].toInt());
    }

    layout->addRow("Tipo *:", tipo);
    layout->addRow("Valor *:", valor);
    layout->addRow("Data *:", data);
    layout->addRow("Descrição *:", descricao);
    layout->addRow("Categoria:", categoria);
    layout->addRow("Projeto:", projeto);

    QDialogButtonBox *botoes = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(botoes, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(botoes);

    if (dialog.exec() != QDialog::Accepted)
        return;

    if (descricao->text().trimmed().isEmpty() || valor->value() <= 0) {
        QMessageBox::warning(this, "Dados incompletos",
                             "Descrição e um valor maior que zero são obrigatórios.");
        return;
    }

    QJsonObject dados;
    dados["tipo"] = tipo->currentData().toString();
    dados["valor"] = valor->value();
    dados["data"] = data->date().toString(Qt::ISODate);
    dados["descricao"] = descricao->text().trimmed();
    dados["categoria"] = categoria->text().trimmed();

    const int projetoId = projeto->currentData().toInt();
    if (projetoId > 0)
        dados["projeto_id"] = projetoId;

    apiClient->criarFinanceiro(dados);
}
