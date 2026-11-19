#include "clienteswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QRegularExpressionValidator>
#include <QRegularExpression>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

namespace {
constexpr int ColRazaoSocial = 0;
constexpr int ColCnpj = 1;
constexpr int ColTelefone = 2;
constexpr int ColEmail = 3;
constexpr int ColProjetos = 4;
constexpr int ColAtivos = 5;

// Colunas que representam campos persistidos (as demais são calculadas).
QString campoDaColuna(int coluna)
{
    switch (coluna) {
    case ColRazaoSocial: return "razao_social";
    case ColCnpj:        return "cnpj";
    case ColTelefone:    return "telefone";
    case ColEmail:       return "email";
    default:             return QString();
    }
}
} // namespace

ClientesWidget::ClientesWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
    , carregando(false)
{
    setupUI();
    connect(apiClient, &ApiClient::clientesReceived, this, &ClientesWidget::onDataReceived);
    connect(apiClient, &ApiClient::clienteCreated, this, &ClientesWidget::onClienteCreated);
    connect(apiClient, &ApiClient::registroAtualizado, this, &ClientesWidget::onRegistroAtualizado);
    connect(searchInput, &QLineEdit::textChanged, this, &ClientesWidget::onFilterChanged);
    connect(table, &QTableWidget::itemChanged, this, &ClientesWidget::onItemChanged);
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
    searchInput->setPlaceholderText("Buscar por razão social, CNPJ ou email...");
    searchInput->setMaximumWidth(320);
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
    carregando = true;
    table->setRowCount(clientes.size());
    for (int i = 0; i < clientes.size(); i++) {
        QJsonObject c = clientes[i].toObject();

        auto *itemRazao = new QTableWidgetItem(c["razao_social"].toString());
        itemRazao->setData(Qt::UserRole, c["id"].toInt());
        table->setItem(i, ColRazaoSocial, itemRazao);
        table->setItem(i, ColCnpj, new QTableWidgetItem(c["cnpj"].toString()));
        table->setItem(i, ColTelefone, new QTableWidgetItem(c["telefone"].toString()));
        table->setItem(i, ColEmail, new QTableWidgetItem(c["email"].toString()));

        auto *itemProjetos = new QTableWidgetItem(QString::number(c["total_projetos"].toInt()));
        itemProjetos->setFlags(itemProjetos->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColProjetos, itemProjetos);

        auto *itemAtivos = new QTableWidgetItem(QString::number(c["projetos_ativos"].toInt()));
        itemAtivos->setFlags(itemAtivos->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColAtivos, itemAtivos);
    }
    table->resizeColumnsToContents();
    carregando = false;
}

void ClientesWidget::applyFilter()
{
    const QString termo = searchInput->text().trimmed().toLower();

    if (termo.isEmpty()) {
        populateTable(allClientes);
        return;
    }

    QJsonArray filtrados;
    for (const auto &item : allClientes) {
        const QJsonObject c = item.toObject();
        const QString alvo = (c["razao_social"].toString() + " " +
                              c["cnpj"].toString() + " " +
                              c["email"].toString()).toLower();
        if (alvo.contains(termo))
            filtrados.append(c);
    }
    populateTable(filtrados);
}

void ClientesWidget::onDataReceived(const QJsonDocument &doc)
{
    if (!doc.isArray())
        return;

    allClientes = doc.array();
    applyFilter();
}

void ClientesWidget::onFilterChanged()
{
    applyFilter();
}

void ClientesWidget::onClienteCreated(const QJsonObject &data)
{
    QMessageBox::information(this, "Cliente cadastrado",
                             QString("Cliente \"%1\" cadastrado com sucesso.").arg(data["razao_social"].toString()));
    refresh();
}

void ClientesWidget::onRegistroAtualizado(const QString &recurso)
{
    if (recurso == "clientes")
        refresh();
}

void ClientesWidget::onItemChanged(QTableWidgetItem *item)
{
    if (carregando || !item)
        return;

    const QString campo = campoDaColuna(item->column());
    QTableWidgetItem *itemId = table->item(item->row(), ColRazaoSocial);
    if (campo.isEmpty() || !itemId)
        return;

    const int id = itemId->data(Qt::UserRole).toInt();
    if (id <= 0)
        return;

    QJsonObject campos;
    campos[campo] = item->text();

    QJsonObject corpo;
    corpo["cliente"] = campos;
    apiClient->atualizarRegistro("clientes/" + QString::number(id), corpo);
}

void ClientesWidget::onNovoCliente()
{
    abrirDialogoNovoCliente();
}

void ClientesWidget::abrirDialogoNovoCliente()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Novo Cliente");
    dialog.setMinimumWidth(420);

    QFormLayout *layout = new QFormLayout(&dialog);

    QLineEdit *razao = new QLineEdit;
    QLineEdit *cnpj = new QLineEdit;
    cnpj->setPlaceholderText("XX.XXX.XXX/XXXX-XX");
    cnpj->setValidator(new QRegularExpressionValidator(
        QRegularExpression("\\d{2}\\.\\d{3}\\.\\d{3}/\\d{4}-\\d{2}"), cnpj));
    QLineEdit *telefone = new QLineEdit;
    telefone->setPlaceholderText("(15) 3456-7890");
    QLineEdit *email = new QLineEdit;
    email->setPlaceholderText("contato@empresa.com.br");
    QLineEdit *endereco = new QLineEdit;
    QLineEdit *contato = new QLineEdit;

    layout->addRow("Razão social *:", razao);
    layout->addRow("CNPJ *:", cnpj);
    layout->addRow("Telefone:", telefone);
    layout->addRow("Email:", email);
    layout->addRow("Endereço:", endereco);
    layout->addRow("Contato responsável:", contato);

    QDialogButtonBox *botoes = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(botoes, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(botoes);

    if (dialog.exec() != QDialog::Accepted)
        return;

    if (razao->text().trimmed().isEmpty() || cnpj->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Dados incompletos", "Razão social e CNPJ são obrigatórios.");
        return;
    }

    QJsonObject dados;
    dados["razao_social"] = razao->text().trimmed();
    dados["cnpj"] = cnpj->text().trimmed();
    dados["telefone"] = telefone->text().trimmed();
    dados["email"] = email->text().trimmed();
    dados["endereco"] = endereco->text().trimmed();
    dados["contato_responsavel"] = contato->text().trimmed();

    apiClient->criarCliente(dados);
}
