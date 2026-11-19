#include "projetoswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QInputDialog>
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
constexpr int ColId = 0;
constexpr int ColTitulo = 1;
constexpr int ColCliente = 2;
constexpr int ColStatus = 3;
constexpr int ColValor = 4;
constexpr int ColAreas = 5;
constexpr int ColHoras = 6;
} // namespace

ProjetosWidget::ProjetosWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
    , carregando(false)
{
    setupUI();
    connect(apiClient, &ApiClient::projetosReceived, this, &ProjetosWidget::onDataReceived);
    connect(apiClient, &ApiClient::clientesReceived, this, &ProjetosWidget::onClientesReceived);
    connect(apiClient, &ApiClient::projetoCreated, this, &ProjetosWidget::onProjetoCreated);
    connect(apiClient, &ApiClient::registroAtualizado, this, &ProjetosWidget::onRegistroAtualizado);
    connect(statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProjetosWidget::onFilterChanged);
    connect(searchInput, &QLineEdit::textChanged, this, &ProjetosWidget::onFilterChanged);
    connect(table, &QTableWidget::itemChanged, this, &ProjetosWidget::onItemChanged);
}

void ProjetosWidget::refresh()
{
    apiClient->getProjetos();
}

void ProjetosWidget::definirPermissaoGerenciar(bool permitido)
{
    for (QPushButton *botao : {aprovarBtn, reprovarBtn, iniciarBtn, concluirBtn}) {
        botao->setEnabled(permitido);
        if (!permitido)
            botao->setToolTip("Seu cargo não permite alterar o status de projetos.");
    }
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
    searchInput->setPlaceholderText("Buscar por título ou cliente...");
    searchInput->setMaximumWidth(250);
    toolbar->addWidget(searchInput);

    toolbar->addWidget(new QLabel("Status:"));
    statusFilter = new QComboBox;
    statusFilter->addItem("Todos", "");
    statusFilter->addItem("Pendente", "pendente");
    statusFilter->addItem("Aprovado", "aprovado");
    statusFilter->addItem("Em Andamento", "em_andamento");
    statusFilter->addItem("Concluído", "concluido");
    statusFilter->addItem("Reprovado", "reprovado");
    statusFilter->addItem("Cancelado", "cancelado");
    statusFilter->setMaximumWidth(150);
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
    table->setEditTriggers(QAbstractItemView::DoubleClicked);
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
    carregando = true;
    table->setRowCount(projetos.size());

    for (int i = 0; i < projetos.size(); i++) {
        QJsonObject p = projetos[i].toObject();
        QJsonObject cliente = p["cliente"].toObject();

        auto *itemId = new QTableWidgetItem(QString::number(p["id"].toInt()));
        itemId->setData(Qt::UserRole, p["id"].toInt());
        table->setItem(i, ColId, itemId);
        table->setItem(i, ColTitulo, new QTableWidgetItem(p["titulo"].toString()));
        table->setItem(i, ColCliente, new QTableWidgetItem(cliente["razao_social"].toString()));

        auto *itemStatus = new QTableWidgetItem(formatSnakeCase(p["status"].toString()));
        itemStatus->setData(Qt::UserRole, p["status"].toString());
        table->setItem(i, ColStatus, itemStatus);

        table->setItem(i, ColValor, new QTableWidgetItem(QString("R$ %1").arg(p["valor"].toDouble(), 0, 'f', 2)));

        QJsonArray areas = p["areas"].toArray();
        QStringList areaNames;
        for (const auto &a : areas)
            areaNames.append(formatSnakeCase(a.toString()));
        table->setItem(i, ColAreas, new QTableWidgetItem(areaNames.join(", ")));

        auto *itemHoras = new QTableWidgetItem(QString::number(p["total_horas"].toInt()) + "h");
        itemHoras->setFlags(itemHoras->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColHoras, itemHoras);

        // Somente título e valor são editáveis inline; status muda por botão
        // e o restante é derivado (cliente, áreas, horas).
        for (int coluna : {ColId, ColCliente, ColStatus, ColAreas}) {
            QTableWidgetItem *item = table->item(i, coluna);
            if (item)
                item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        }
    }

    table->resizeColumnsToContents();
    carregando = false;
}

void ProjetosWidget::onDataReceived(const QJsonDocument &doc)
{
    if (!doc.isArray())
        return;

    allProjetos = doc.array();
    applyFilter();
}

void ProjetosWidget::onClientesReceived(const QJsonDocument &doc)
{
    if (doc.isArray())
        allClientes = doc.array();
}

void ProjetosWidget::onProjetoCreated(const QJsonObject &data)
{
    QMessageBox::information(this, "Projeto criado",
                             QString("Projeto \"%1\" criado com status %2.")
                                 .arg(data["titulo"].toString(), formatSnakeCase(data["status"].toString())));
    refresh();
}

void ProjetosWidget::onRegistroAtualizado(const QString &recurso)
{
    if (recurso == "projetos")
        refresh();
}

void ProjetosWidget::onFilterChanged()
{
    applyFilter();
}

void ProjetosWidget::applyFilter()
{
    const QString searchText = searchInput->text().trimmed().toLower();
    const QString statusText = statusFilter->currentData().toString();

    QJsonArray filtered;
    for (const auto &item : allProjetos) {
        QJsonObject p = item.toObject();
        QJsonObject cliente = p["cliente"].toObject();

        const bool matchStatus = statusText.isEmpty() || p["status"].toString() == statusText;
        const bool matchSearch = searchText.isEmpty()
            || p["titulo"].toString().toLower().contains(searchText)
            || cliente["razao_social"].toString().toLower().contains(searchText);

        if (matchStatus && matchSearch)
            filtered.append(p);
    }

    populateTable(filtered);
}

void ProjetosWidget::onItemChanged(QTableWidgetItem *item)
{
    if (carregando || !item)
        return;

    if (item->column() != ColTitulo && item->column() != ColValor)
        return;

    QTableWidgetItem *itemId = table->item(item->row(), ColId);
    if (!itemId)
        return;

    const int id = itemId->data(Qt::UserRole).toInt();
    if (id <= 0)
        return;

    QJsonObject campos;
    if (item->column() == ColTitulo) {
        campos["titulo"] = item->text().trimmed();
    } else {
        const QString numero = item->text().remove("R$").remove('.').replace(',', '.').trimmed();
        bool ok = false;
        const double valor = numero.toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Valor inválido", "Informe um valor numérico, por exemplo 15000.00.");
            refresh();
            return;
        }
        campos["valor"] = valor;
    }

    QJsonObject corpo;
    corpo["projeto"] = campos;
    apiClient->atualizarRegistro("projetos/" + QString::number(id), corpo);
}

int ProjetosWidget::idSelecionado() const
{
    const int row = table->currentRow();
    if (row < 0)
        return -1;

    QTableWidgetItem *itemId = table->item(row, ColId);
    return itemId ? itemId->data(Qt::UserRole).toInt() : -1;
}

void ProjetosWidget::onNovoProjeto()
{
    abrirDialogoNovoProjeto();
}

void ProjetosWidget::abrirDialogoNovoProjeto()
{
    if (allClientes.isEmpty()) {
        QMessageBox::information(this, "Clientes não carregados",
                                 "Abra a tela de Clientes antes de cadastrar um projeto, "
                                 "para que a lista de clientes seja carregada.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Novo Projeto");
    dialog.setMinimumWidth(460);

    QFormLayout *layout = new QFormLayout(&dialog);

    QLineEdit *titulo = new QLineEdit;
    QComboBox *cliente = new QComboBox;
    for (const auto &item : allClientes) {
        const QJsonObject c = item.toObject();
        cliente->addItem(c["razao_social"].toString(), c["id"].toInt());
    }
    QDoubleSpinBox *valor = new QDoubleSpinBox;
    valor->setRange(0, 10000000);
    valor->setDecimals(2);
    valor->setPrefix("R$ ");
    QDateEdit *prazo = new QDateEdit(QDate::currentDate().addDays(90));
    prazo->setCalendarPopup(true);
    prazo->setDisplayFormat("dd/MM/yyyy");
    QLineEdit *descricao = new QLineEdit;

    layout->addRow("Título *:", titulo);
    layout->addRow("Cliente *:", cliente);
    layout->addRow("Valor:", valor);
    layout->addRow("Prazo:", prazo);
    layout->addRow("Descrição:", descricao);

    QDialogButtonBox *botoes = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(botoes, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(botoes);

    if (dialog.exec() != QDialog::Accepted)
        return;

    if (titulo->text().trimmed().size() < 5) {
        QMessageBox::warning(this, "Título inválido", "O título precisa ter pelo menos 5 caracteres.");
        return;
    }

    QJsonObject dados;
    dados["titulo"] = titulo->text().trimmed();
    dados["cliente_id"] = cliente->currentData().toInt();
    dados["valor"] = valor->value();
    dados["prazo"] = prazo->date().toString(Qt::ISODate);
    dados["descricao"] = descricao->text().trimmed();

    apiClient->criarProjeto(dados);
}

void ProjetosWidget::onAprovar()
{
    const int id = idSelecionado();
    if (id < 0) {
        QMessageBox::warning(this, "Erro", "Selecione um projeto.");
        return;
    }
    apiClient->aprovarProjeto(id);
}

void ProjetosWidget::onReprovar()
{
    const int id = idSelecionado();
    if (id < 0) {
        QMessageBox::warning(this, "Erro", "Selecione um projeto.");
        return;
    }

    bool ok = false;
    const QString motivo = QInputDialog::getMultiLineText(
        this, "Reprovar projeto", "Motivo da reprovação (opcional):", QString(), &ok);
    if (!ok)
        return;

    apiClient->reprovarProjeto(id, motivo.trimmed());
}

void ProjetosWidget::onIniciar()
{
    const int id = idSelecionado();
    if (id < 0) {
        QMessageBox::warning(this, "Erro", "Selecione um projeto.");
        return;
    }
    apiClient->iniciarProjeto(id);
}

void ProjetosWidget::onConcluir()
{
    const int id = idSelecionado();
    if (id < 0) {
        QMessageBox::warning(this, "Erro", "Selecione um projeto.");
        return;
    }
    apiClient->concluirProjeto(id);
}
