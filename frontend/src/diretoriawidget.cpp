#include "diretoriawidget.h"
#include "formatutils.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDateEdit>
#include <QJsonArray>
#include <QJsonObject>
#include <QFrame>

namespace {
constexpr int ColNome = 0;
constexpr int ColRa = 1;
constexpr int ColCurso = 2;
constexpr int ColCargo = 3;
constexpr int ColMandato = 4;
constexpr int ColDisponibilidade = 5;

const QStringList CARGOS = {
    "Presidente", "Vice-Presidente", "Diretor-Academico", "Diretor-Financeiro",
    "Diretor-Comercial", "Diretor-Administrativo", "Diretor-Tecnico"
};
} // namespace

DiretoriaWidget::DiretoriaWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
    , carregando(false)
    , podeAdministrar(false)
{
    setupUI();
    connect(apiClient, &ApiClient::diretoriasReceived, this, &DiretoriaWidget::onDataReceived);
    connect(apiClient, &ApiClient::diretoriaCreated, this, &DiretoriaWidget::onDiretoriaCreated);
}

void DiretoriaWidget::refresh()
{
    apiClient->getDiretorias();
}

void DiretoriaWidget::definirPermissaoAdministrar(bool permitido)
{
    podeAdministrar = permitido;
    novoBtn->setEnabled(permitido);
    if (!permitido)
        novoBtn->setToolTip("Apenas a presidência pode cadastrar membros da diretoria.");
}

void DiretoriaWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Diretoria");
    title->setStyleSheet("font-size: 20px; font-weight: 700; color: #0F172A;");
    mainLayout->addWidget(title);

    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);

    QHBoxLayout *toolbar = new QHBoxLayout;
    toolbar->addStretch();

    novoBtn = new QPushButton("Novo Membro...");
    connect(novoBtn, &QPushButton::clicked, this, &DiretoriaWidget::onNovaDiretoria);
    toolbar->addWidget(novoBtn);
    mainLayout->addLayout(toolbar);

    table = new QTableWidget;
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Nome", "RA", "Curso", "Cargo", "Mandato", "Disponibilidade"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);

    QLabel *nota = new QLabel("As permissões de cada cargo são aplicadas no servidor "
                              "(e refletidas nos botões das outras telas).");
    nota->setStyleSheet("color: #64748B; font-size: 10px;");
    mainLayout->addWidget(nota);
}

void DiretoriaWidget::populateTable(const QJsonArray &diretorias)
{
    carregando = true;
    table->setRowCount(diretorias.size());

    for (int i = 0; i < diretorias.size(); i++) {
        const QJsonObject d = diretorias[i].toObject();

        table->setItem(i, ColNome, new QTableWidgetItem(d["nome"].toString()));
        table->setItem(i, ColRa, new QTableWidgetItem(d["ra"].toString()));
        table->setItem(i, ColCurso, new QTableWidgetItem(d["curso"].toString()));
        table->setItem(i, ColCargo, new QTableWidgetItem(d["cargo"].toString()));

        const QString inicio = formatarData(d["mandato_inicio"].toString());
        const QString fim = formatarData(d["mandato_fim"].toString());
        const QString mandato = inicio.isEmpty() && fim.isEmpty()
            ? QString("-")
            : QString("%1 a %2").arg(inicio.isEmpty() ? "?" : inicio, fim.isEmpty() ? "?" : fim);
        table->setItem(i, ColMandato, new QTableWidgetItem(mandato));

        table->setItem(i, ColDisponibilidade, new QTableWidgetItem(d["disponibilidade"].toString()));
    }

    table->resizeColumnsToContents();
    carregando = false;
}

void DiretoriaWidget::onDataReceived(const QJsonDocument &doc)
{
    if (!doc.isArray())
        return;

    allDiretorias = doc.array();
    populateTable(allDiretorias);
}

void DiretoriaWidget::onDiretoriaCreated(const QJsonObject &data)
{
    QMessageBox::information(this, "Membro cadastrado",
                             QString("Membro \"%1\" (%2) cadastrado com sucesso.")
                                 .arg(data["nome"].toString(), data["cargo"].toString()));
    refresh();
}

void DiretoriaWidget::onNovaDiretoria()
{
    abrirDialogoNovaDiretoria();
}

void DiretoriaWidget::abrirDialogoNovaDiretoria()
{
    if (!podeAdministrar)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle("Novo Membro da Diretoria");
    dialog.setMinimumWidth(460);

    QFormLayout *layout = new QFormLayout(&dialog);

    QLineEdit *nome = new QLineEdit;
    QLineEdit *ra = new QLineEdit;
    QLineEdit *curso = new QLineEdit;
    QComboBox *cargo = new QComboBox;
    cargo->addItems(CARGOS);
    QSpinBox *idade = new QSpinBox;
    idade->setRange(16, 99);
    QLineEdit *disponibilidade = new QLineEdit;
    disponibilidade->setPlaceholderText("Ex.: 20h/semana");
    QDateEdit *mandatoInicio = new QDateEdit(QDate::currentDate());
    mandatoInicio->setCalendarPopup(true);
    mandatoInicio->setDisplayFormat("dd/MM/yyyy");
    QDateEdit *mandatoFim = new QDateEdit(QDate::currentDate().addYears(1));
    mandatoFim->setCalendarPopup(true);
    mandatoFim->setDisplayFormat("dd/MM/yyyy");
    QLineEdit *senha = new QLineEdit;
    senha->setEchoMode(QLineEdit::Password);
    senha->setPlaceholderText("mínimo 6 caracteres");

    layout->addRow("Nome *:", nome);
    layout->addRow("RA *:", ra);
    layout->addRow("Curso *:", curso);
    layout->addRow("Cargo *:", cargo);
    layout->addRow("Idade:", idade);
    layout->addRow("Disponibilidade:", disponibilidade);
    layout->addRow("Mandato início:", mandatoInicio);
    layout->addRow("Mandato fim:", mandatoFim);
    layout->addRow("Senha *:", senha);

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

    if (senha->text().size() < 6) {
        QMessageBox::warning(this, "Senha inválida", "A senha precisa ter pelo menos 6 caracteres.");
        return;
    }

    if (mandatoFim->date() < mandatoInicio->date()) {
        QMessageBox::warning(this, "Mandato inválido", "O fim do mandato deve ser posterior ao início.");
        return;
    }

    QJsonObject dados;
    dados["nome"] = nome->text().trimmed();
    dados["ra"] = ra->text().trimmed();
    dados["curso"] = curso->text().trimmed();
    dados["cargo"] = cargo->currentText();
    dados["idade"] = idade->value();
    dados["disponibilidade"] = disponibilidade->text().trimmed();
    dados["mandato_inicio"] = mandatoInicio->date().toString(Qt::ISODate);
    dados["mandato_fim"] = mandatoFim->date().toString(Qt::ISODate);
    dados["senha"] = senha->text();

    apiClient->criarDiretoria(dados);
}
