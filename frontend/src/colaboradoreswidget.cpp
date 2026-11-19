#include "colaboradoreswidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

namespace {
constexpr int ColNome = 0;
constexpr int ColRa = 1;
constexpr int ColCurso = 2;
constexpr int ColPeriodo = 3;
constexpr int ColHorasAacc = 4;
constexpr int ColDisponivel = 5;
constexpr int ColProjetos = 6;

QString campoDaColuna(int coluna)
{
    switch (coluna) {
    case ColNome:      return "nome";
    case ColRa:        return "ra";
    case ColCurso:     return "curso";
    case ColPeriodo:   return "periodo";
    case ColHorasAacc: return "horas_aacc";
    default:           return QString();
    }
}
} // namespace

ColaboradoresWidget::ColaboradoresWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
    , novoBtn(nullptr)
    , carregando(false)
{
    setupUI();
    connect(apiClient, &ApiClient::colaboradoresReceived, this, &ColaboradoresWidget::onDataReceived);
    connect(apiClient, &ApiClient::colaboradorCreated, this, &ColaboradoresWidget::onColaboradorCreated);
    connect(apiClient, &ApiClient::registroAtualizado, this, &ColaboradoresWidget::onRegistroAtualizado);
    connect(searchInput, &QLineEdit::textChanged, this, &ColaboradoresWidget::onFilterChanged);
    connect(table, &QTableWidget::itemChanged, this, &ColaboradoresWidget::onItemChanged);
}

void ColaboradoresWidget::refresh()
{
    apiClient->getColaboradores();
}

void ColaboradoresWidget::definirPermissaoCadastrar(bool permitido)
{
    if (novoBtn) {
        novoBtn->setEnabled(permitido);
        if (!permitido)
            novoBtn->setToolTip("Seu cargo não permite cadastrar colaboradores.");
    }
    // Edição inline também é bloqueada: o backend recusaria com 403.
    table->setEditTriggers(permitido
        ? QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked
        : QAbstractItemView::NoEditTriggers);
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
    searchInput->setPlaceholderText("Buscar por nome, RA ou curso...");
    searchInput->setMaximumWidth(320);
    toolbar->addWidget(new QLabel("Filtro:"));
    toolbar->addWidget(searchInput);
    toolbar->addStretch();

    novoBtn = new QPushButton("Novo Colaborador...");
    connect(novoBtn, &QPushButton::clicked, this, &ColaboradoresWidget::onNovoColaborador);
    toolbar->addWidget(novoBtn);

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
    carregando = true;
    table->setRowCount(colaboradores.size());
    for (int i = 0; i < colaboradores.size(); i++) {
        QJsonObject c = colaboradores[i].toObject();

        auto *itemNome = new QTableWidgetItem(c["nome"].toString());
        itemNome->setData(Qt::UserRole, c["id"].toInt());
        table->setItem(i, ColNome, itemNome);
        table->setItem(i, ColRa, new QTableWidgetItem(c["ra"].toString()));
        table->setItem(i, ColCurso, new QTableWidgetItem(formatSnakeCase(c["curso"].toString())));
        table->setItem(i, ColPeriodo, new QTableWidgetItem(QString::number(c["periodo"].toInt())));
        table->setItem(i, ColHorasAacc, new QTableWidgetItem(QString::number(c["horas_aacc"].toInt()) + "h"));

        auto *itemDisponivel = new QTableWidgetItem(QString::number(c["horas_disponiveis"].toInt()) + "h");
        auto *itemProjetos = new QTableWidgetItem(QString::number(c["projetos_count"].toInt()));
        itemDisponivel->setFlags(itemDisponivel->flags() & ~Qt::ItemIsEditable);
        itemProjetos->setFlags(itemProjetos->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, ColDisponivel, itemDisponivel);
        table->setItem(i, ColProjetos, itemProjetos);

        if (c["lotado"].toBool()) {
            itemDisponivel->setForeground(QBrush(QColor(200, 0, 0)));
            itemDisponivel->setToolTip("Colaborador lotado (480h)");
        }
    }
    table->resizeColumnsToContents();
    carregando = false;
}

void ColaboradoresWidget::applyFilter()
{
    const QString termo = searchInput->text().trimmed().toLower();

    if (termo.isEmpty()) {
        populateTable(allColaboradores);
        return;
    }

    QJsonArray filtrados;
    for (const auto &item : allColaboradores) {
        const QJsonObject c = item.toObject();
        const QString alvo = (c["nome"].toString() + " " +
                              c["ra"].toString() + " " +
                              c["curso"].toString()).toLower();
        if (alvo.contains(termo))
            filtrados.append(c);
    }
    populateTable(filtrados);
}

void ColaboradoresWidget::onDataReceived(const QJsonDocument &doc)
{
    if (!doc.isArray())
        return;

    allColaboradores = doc.array();
    applyFilter();
}

void ColaboradoresWidget::onFilterChanged()
{
    applyFilter();
}

void ColaboradoresWidget::onColaboradorCreated(const QJsonObject &data)
{
    QMessageBox::information(this, "Colaborador cadastrado",
                             QString("Colaborador \"%1\" cadastrado com sucesso.").arg(data["nome"].toString()));
    refresh();
}

void ColaboradoresWidget::onRegistroAtualizado(const QString &recurso)
{
    if (recurso == "colaboradores")
        refresh();
}

void ColaboradoresWidget::onItemChanged(QTableWidgetItem *item)
{
    if (carregando || !item)
        return;

    const QString campo = campoDaColuna(item->column());
    QTableWidgetItem *itemId = table->item(item->row(), ColNome);
    if (campo.isEmpty() || !itemId)
        return;

    const int id = itemId->data(Qt::UserRole).toInt();
    if (id <= 0)
        return;

    QJsonObject campos;
    if (campo == "periodo" || campo == "horas_aacc") {
        bool ok = false;
        const int valor = item->text().remove('h').trimmed().toInt(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Valor inválido", "Informe um número inteiro.");
            refresh();
            return;
        }
        campos[campo] = valor;
    } else {
        campos[campo] = item->text();
    }

    QJsonObject corpo;
    corpo["colaborador"] = campos;
    apiClient->atualizarRegistro("colaboradores/" + QString::number(id), corpo);
}

void ColaboradoresWidget::onNovoColaborador()
{
    abrirDialogoNovoColaborador();
}

void ColaboradoresWidget::abrirDialogoNovoColaborador()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Novo Colaborador");
    dialog.setMinimumWidth(420);

    QFormLayout *layout = new QFormLayout(&dialog);

    QLineEdit *nome = new QLineEdit;
    QLineEdit *ra = new QLineEdit;
    QLineEdit *curso = new QLineEdit;
    QLineEdit *skills = new QLineEdit;
    skills->setPlaceholderText("Python, GIS, Lean...");
    QSpinBox *periodo = new QSpinBox;
    periodo->setRange(1, 10);
    QSpinBox *horas = new QSpinBox;
    horas->setRange(0, 480);
    horas->setSuffix(" h");

    layout->addRow("Nome *:", nome);
    layout->addRow("RA *:", ra);
    layout->addRow("Curso *:", curso);
    layout->addRow("Período:", periodo);
    layout->addRow("Skills:", skills);
    layout->addRow("Horas AACC:", horas);

    QDialogButtonBox *botoes = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(botoes, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(botoes);

    if (dialog.exec() != QDialog::Accepted)
        return;

    if (nome->text().trimmed().isEmpty() || ra->text().trimmed().isEmpty() ||
        curso->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Dados incompletos", "Nome, RA e curso são obrigatórios.");
        return;
    }

    QJsonObject dados;
    dados["nome"] = nome->text().trimmed();
    dados["ra"] = ra->text().trimmed();
    dados["curso"] = curso->text().trimmed();
    dados["periodo"] = periodo->value();
    dados["skills"] = skills->text().trimmed();
    dados["horas_aacc"] = horas->value();

    apiClient->criarColaborador(dados);
}
