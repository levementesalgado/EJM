#include "dashboardwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QHeaderView>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QToolTip>
#include <QCursor>
#include <QFont>
#include <QHash>
#include <algorithm>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QAreaSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QHorizontalBarSeries>
#include <QtCharts/QHorizontalStackedBarSeries>
#include "formatutils.h"

using namespace QtCharts;

namespace {

const QColor COR_FUNDO("#F1F5F9");
const QColor COR_TEXTO("#0F172A");
const QColor COR_MUTED("#64748B");
const QColor COR_BORDA("#E2E8F0");
const QColor COR_GRADE("#E2E8F0");
const QColor COR_AZUL("#2563EB");
const QColor COR_VERDE("#10B981");
const QColor COR_VERMELHO("#EF4444");
const QColor COR_LARANJA("#F59E0B");
const QColor COR_ROXO("#8B5CF6");
const QColor COR_CIANO("#06B6D4");
const QColor COR_ROSA("#EC4899");
const QColor COR_SLATE("#64748B");

const QList<QColor> PALETA = {
    QColor("#2563EB"), QColor("#10B981"), QColor("#F59E0B"), QColor("#EF4444"),
    QColor("#8B5CF6"), QColor("#06B6D4"), QColor("#EC4899"), QColor("#14B8A6"),
    QColor("#F97316"), QColor("#64748B")
};

QFont fonte(int tamanho, int peso = QFont::Normal)
{
    QFont f("DejaVu Sans", tamanho);
    f.setWeight(peso);
    return f;
}

/// Remove séries e eixos antigos antes de repopular o gráfico.
void limparGrafico(QChart *chart)
{
    chart->removeAllSeries();

    const QList<QAbstractAxis *> eixos = chart->axes();
    for (QAbstractAxis *eixo : eixos) {
        chart->removeAxis(eixo);
        delete eixo;
    }
    chart->setTitle(QString());
}

void mostrarSemDados(QChart *chart)
{
    limparGrafico(chart);
    chart->setTitle("Sem dados para exibir");
    chart->setTitleFont(fonte(9));
    chart->setTitleBrush(QBrush(QColor("#94A3B8")));
    chart->legend()->setVisible(false);
}

void estilizarChart(QChart *chart)
{
    chart->setBackgroundVisible(false);
    chart->setPlotAreaBackgroundVisible(false);
    chart->setMargins(QMargins(4, 4, 4, 4));
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->setAnimationDuration(420);
    chart->legend()->setFont(fonte(8));
    chart->legend()->setLabelColor(COR_MUTED);
    chart->legend()->setMarkerShape(QLegend::MarkerShapeCircle);
}

QString encurtar(const QString &texto, int maximo = 24)
{
    return texto.size() > maximo ? texto.left(maximo - 1) + "…" : texto;
}

QColor corPorChave(const QString &chave)
{
    static const QHash<QString, QColor> cores = {
        { "pendente", COR_LARANJA }, { "aprovado", COR_AZUL },
        { "reprovado", COR_VERMELHO }, { "em_andamento", COR_ROXO },
        { "concluido", COR_VERDE }, { "cancelado", COR_SLATE },
        { "rascunho", QColor("#94A3B8") }, { "ativo", COR_AZUL },
        { "finalizado", COR_VERDE }, { "analisando", COR_CIANO },
        { "convertido", COR_VERDE }, { "perdido", COR_VERMELHO },
        { "entrada", COR_VERDE }, { "saida", COR_VERMELHO },
        { "despesa", COR_LARANJA }, { "infraestrutura", COR_ROXO },
        { "evento", COR_CIANO }
    };
    return cores.value(chave);
}

QValueAxis *criarEixoValor(double maximo, double minimo = 0.0)
{
    auto *eixo = new QValueAxis;
    eixo->setLabelFormat("%.0f");
    const double topo = maximo > 0 ? maximo * 1.12 : 5.0;
    eixo->setRange(minimo, topo > minimo ? topo : minimo + 5.0);
    eixo->setGridLineVisible(true);
    eixo->setGridLineColor(COR_GRADE);
    eixo->setLineVisible(false);
    eixo->setLabelsColor(COR_MUTED);
    eixo->setLabelsFont(fonte(8));
    eixo->setMinorGridLineVisible(false);
    return eixo;
}

QBarCategoryAxis *criarEixoCategoria(const QStringList &rotulos, int angulo = 0)
{
    auto *eixo = new QBarCategoryAxis;
    eixo->append(rotulos);
    eixo->setLabelsColor(COR_MUTED);
    eixo->setLabelsFont(fonte(8));
    eixo->setLineVisible(false);
    eixo->setGridLineVisible(false);
    eixo->setLabelsAngle(angulo);
    return eixo;
}

enum class FormatoValor { Contagem, Dinheiro, Horas };

QString formatarValor(double valor, FormatoValor formato)
{
    switch (formato) {
    case FormatoValor::Dinheiro: return formatarMoedaCompacta(valor);
    case FormatoValor::Horas: return QString("%1 h").arg(valor, 0, 'f', 0);
    default: return QString::number(valor, 'g', 5);
    }
}

/// Donut com legenda lateral, tooltip e agrupamento do excedente em "Outros".
void montarDonut(QChart *chart, const QJsonArray &itens, const QString &campo,
                 bool usarCorPorChave, FormatoValor formato = FormatoValor::Contagem,
                 int maximoFatias = 7)
{
    struct Fatia {
        QString rotulo;
        double valor;
        QColor cor;
    };
    QList<Fatia> fatias;
    int indice = 0;

    for (const auto &item : itens) {
        const QJsonObject obj = item.toObject();
        const double valor = obj[campo].toDouble();
        if (valor <= 0)
            continue;
        const QString chave = obj["chave"].toString();
        QColor cor = usarCorPorChave ? corPorChave(chave) : QColor();
        if (!cor.isValid())
            cor = PALETA[indice % PALETA.size()];
        fatias.append({ formatSnakeCase(chave), valor, cor });
        indice++;
    }

    if (fatias.isEmpty()) {
        mostrarSemDados(chart);
        return;
    }

    if (fatias.size() > maximoFatias) {
        Fatia outros { "Outros", 0, QColor("#CBD5E1") };
        while (fatias.size() >= maximoFatias) {
            outros.valor += fatias.takeLast().valor;
        }
        fatias.append(outros);
    }

    limparGrafico(chart);
    auto *serie = new QPieSeries;
    serie->setHoleSize(0.44);
    serie->setPieSize(0.52);

    double total = 0;
    for (const Fatia &fatia : fatias)
        total += fatia.valor;

    for (const Fatia &fatia : fatias) {
        QString valorLegenda = formatarValor(fatia.valor, formato);
        if (formato == FormatoValor::Dinheiro)
            valorLegenda = formatarMoedaCompacta(fatia.valor).remove("R$ ");
        QPieSlice *slice = serie->append(
            QString("%1 %2").arg(fatia.rotulo, valorLegenda),
            fatia.valor);
        slice->setBrush(fatia.cor);
        slice->setBorderColor(Qt::white);
        slice->setBorderWidth(2);
        slice->setLabelVisible(false);

        const double percentual = total > 0 ? fatia.valor / total * 100.0 : 0;
        const QString texto = QString("%1\n%2 (%3%)")
            .arg(fatia.rotulo, formatarValor(fatia.valor, formato))
            .arg(percentual, 0, 'f', 1);
        QObject::connect(slice, &QPieSlice::hovered, chart, [texto](bool estado) {
            if (estado)
                QToolTip::showText(QCursor::pos(), texto);
            else
                QToolTip::hideText();
        });
    }

    chart->addSeries(serie);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignRight);
    chart->legend()->setFont(fonte(7));
}

/// Barras horizontais ordenadas do maior para o menor.
void montarBarrasHorizontais(QChart *chart, const QJsonArray &itens, const QString &campo,
                             const QColor &cor, FormatoValor formato = FormatoValor::Contagem,
                             int maximoItens = 10)
{
    struct Barra {
        QString rotulo;
        double valor;
        QColor cor;
    };
    QList<Barra> barras;
    int indice = 0;

    for (const auto &item : itens) {
        const QJsonObject obj = item.toObject();
        const double valor = obj[campo].toDouble();
        if (valor <= 0)
            continue;
        const QString chave = obj["chave"].toString();
        QColor corBarra = formato == FormatoValor::Dinheiro ? PALETA[indice % PALETA.size()] : cor;
        if (cor == QColor()) {
            corBarra = corPorChave(chave);
            if (!corBarra.isValid())
                corBarra = PALETA[indice % PALETA.size()];
        }
        barras.append({ chave, valor, corBarra });
        if (++indice >= maximoItens)
            break;
    }

    if (barras.isEmpty()) {
        mostrarSemDados(chart);
        return;
    }

    limparGrafico(chart);
    auto *serie = new QHorizontalBarSeries;
    auto *conjunto = new QBarSet(campo);
    conjunto->setBorderColor(Qt::transparent);
    conjunto->setColor(cor.isValid() ? cor : COR_AZUL);

    QStringList rotulos;
    QStringList textos;
    double maximo = 0;
    for (const Barra &barra : barras) {
        *conjunto << barra.valor;
        rotulos << encurtar(barra.rotulo, 26);
        textos << QString("%1: %2").arg(barra.rotulo, formatarValor(barra.valor, formato));
        maximo = qMax(maximo, barra.valor);
    }
    if (formato != FormatoValor::Dinheiro) {
        conjunto->setLabelColor(COR_TEXTO);
        conjunto->setLabelFont(fonte(8));
        serie->setLabelsVisible(true);
        serie->setLabelsFormat("@value");
    }
    QObject::connect(conjunto, &QBarSet::hovered, chart, [textos](bool estado, int indice) {
        if (estado && indice >= 0 && indice < textos.size())
            QToolTip::showText(QCursor::pos(), textos.at(indice));
        else
            QToolTip::hideText();
    });
    serie->append(conjunto);
    serie->setBarWidth(0.62);
    chart->addSeries(serie);

    auto *eixoY = criarEixoCategoria(rotulos);
    auto *eixoX = criarEixoValor(maximo);
    chart->addAxis(eixoY, Qt::AlignLeft);
    chart->addAxis(eixoX, Qt::AlignBottom);
    serie->attachAxis(eixoY);
    serie->attachAxis(eixoX);
    chart->legend()->setVisible(false);

    if (formato == FormatoValor::Dinheiro) {
        // Sem rótulos por barra: o tooltip nativo do Qt Charts não é
        // suficiente em barras, então mostramos o total no subtítulo do card.
        chart->setTitle(QString());
    }
}

/// Barras verticais com rótulos de valor.
void montarBarrasVerticais(QChart *chart, const QJsonArray &itens, const QString &campo,
                           const QColor &cor, bool usarCorPorChave = false,
                           bool mostrarRotulos = true)
{
    Q_UNUSED(usarCorPorChave);
    QStringList rotulos;
    QList<double> valores;
    double maximo = 0;

    for (const auto &item : itens) {
        const QJsonObject obj = item.toObject();
        const double valor = obj[campo].toDouble();
        rotulos << encurtar(formatSnakeCase(obj["chave"].toString()), 14);
        valores << valor;
        maximo = qMax(maximo, valor);
    }

    const bool temValor = std::any_of(valores.cbegin(), valores.cend(),
                                      [](double valor) { return valor > 0; });
    if (rotulos.isEmpty() || !temValor) {
        mostrarSemDados(chart);
        return;
    }

    limparGrafico(chart);
    auto *serie = new QBarSeries;
    auto *conjunto = new QBarSet(formatSnakeCase(campo));
    conjunto->setColor(cor.isValid() ? cor : COR_AZUL);
    conjunto->setBorderColor(Qt::transparent);
    for (double valor : valores)
        *conjunto << valor;
    if (mostrarRotulos) {
        serie->setLabelsVisible(true);
        serie->setLabelsFormat("@value");
        conjunto->setLabelColor(COR_TEXTO);
        conjunto->setLabelFont(fonte(8));
    }
    serie->append(conjunto);
    serie->setBarWidth(0.55);
    chart->addSeries(serie);

    const int maiorRotulo = std::max_element(rotulos.cbegin(), rotulos.cend(),
        [](const QString &a, const QString &b) { return a.size() < b.size(); })->size();
    const bool precisaRotacionar = rotulos.size() > 6 || maiorRotulo > 12;
    auto *eixoX = criarEixoCategoria(rotulos, precisaRotacionar ? -25 : 0);
    auto *eixoY = criarEixoValor(maximo);
    chart->addAxis(eixoX, Qt::AlignBottom);
    chart->addAxis(eixoY, Qt::AlignLeft);
    serie->attachAxis(eixoX);
    serie->attachAxis(eixoY);
    chart->legend()->setVisible(false);
}

} // namespace

DashboardWidget::DashboardWidget(ApiClient *client, QWidget *parent)
    : QWidget(parent)
    , apiClient(client)
{
    setupUI();
    connect(apiClient, &ApiClient::dashboardReceived, this, &DashboardWidget::onDataReceived);
    connect(apiClient, &ApiClient::graficosReceived, this, &DashboardWidget::onGraficosReceived);
}

void DashboardWidget::refresh()
{
    apiClient->getDashboard();
    apiClient->getGraficos();
}

QWidget* DashboardWidget::criarSecao(const QString &titulo, const QString &descricao)
{
    QWidget *secao = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(secao);
    layout->setContentsMargins(2, 10, 2, 0);
    layout->setSpacing(2);

    QLabel *tituloLabel = new QLabel(titulo);
    tituloLabel->setStyleSheet("font-size: 15px; font-weight: 700; color: #0F172A; background: transparent;");
    layout->addWidget(tituloLabel);
    if (!descricao.isEmpty()) {
        QLabel *descricaoLabel = new QLabel(descricao);
        descricaoLabel->setStyleSheet("font-size: 10px; color: #64748B; background: transparent;");
        layout->addWidget(descricaoLabel);
    }
    return secao;
}

QWidget* DashboardWidget::criarKpi(const QString &titulo, const QColor &cor,
                                   QLabel **valor, QLabel **detalhe)
{
    QFrame *card = new QFrame;
    card->setObjectName("kpiCard");
    card->setStyleSheet(
        "QFrame#kpiCard { background: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 12px; }"
        "QFrame#kpiCard QLabel { border: none; background: transparent; }");

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(12);

    QFrame *faixa = new QFrame;
    faixa->setFixedWidth(4);
    faixa->setStyleSheet(QString("background: %1; border: none; border-radius: 2px;").arg(cor.name()));
    layout->addWidget(faixa);

    QVBoxLayout *textos = new QVBoxLayout;
    textos->setSpacing(2);

    QLabel *tituloLabel = new QLabel(titulo.toUpper());
    tituloLabel->setStyleSheet("font-size: 9px; font-weight: 600; color: #64748B; letter-spacing: 0.5px;");
    textos->addWidget(tituloLabel);

    *valor = new QLabel("--");
    (*valor)->setStyleSheet("font-size: 21px; font-weight: 700; color: #0F172A;");
    textos->addWidget(*valor);

    *detalhe = new QLabel(QString());
    (*detalhe)->setStyleSheet("font-size: 9px; color: #94A3B8;");
    textos->addWidget(*detalhe);

    layout->addLayout(textos, 1);
    return card;
}

QWidget* DashboardWidget::criarChartCard(QChart *chart, const QString &titulo, const QString &subtitulo, int altura)
{
    QFrame *card = new QFrame;
    card->setObjectName("chartCard");
    card->setStyleSheet(
        "QFrame#chartCard { background: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 12px; }"
        "QFrame#chartCard QLabel { border: none; background: transparent; }");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 10);
    layout->setSpacing(2);

    QLabel *tituloLabel = new QLabel(titulo);
    tituloLabel->setStyleSheet("font-size: 12px; font-weight: 600; color: #0F172A;");
    layout->addWidget(tituloLabel);

    if (!subtitulo.isEmpty()) {
        QLabel *subLabel = new QLabel(subtitulo);
        subLabel->setStyleSheet("font-size: 10px; color: #64748B;");
        subLabel->setWordWrap(true);
        layout->addWidget(subLabel);
    }

    estilizarChart(chart);
    QChartView *view = new QChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->setFrameShape(QFrame::NoFrame);
    view->setStyleSheet("background: transparent; border: none;");
    view->setMinimumHeight(altura);
    layout->addWidget(view, 1);

    return card;
}

void DashboardWidget::setupUI()
{
    QVBoxLayout *externo = new QVBoxLayout(this);
    externo->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea { background: #F1F5F9; border: none; }");
    externo->addWidget(scroll);

    QWidget *conteudo = new QWidget;
    conteudo->setObjectName("dashboardContent");
    conteudo->setStyleSheet("#dashboardContent { background: #F1F5F9; }");
    QVBoxLayout *mainLayout = new QVBoxLayout(conteudo);
    mainLayout->setContentsMargins(24, 20, 24, 28);
    mainLayout->setSpacing(14);

    // Cabeçalho
    QHBoxLayout *cabecalho = new QHBoxLayout;
    QVBoxLayout *titulos = new QVBoxLayout;
    titulos->setSpacing(2);
    QLabel *title = new QLabel("Painel de Decisão");
    title->setStyleSheet("font-size: 24px; font-weight: 700; color: #0F172A; background: transparent;");
    titulos->addWidget(title);
    QLabel *subtitle = new QLabel(
        "Indicadores estratégicos, financeiros e operacionais para orientar as decisões da diretoria.");
    subtitle->setStyleSheet("font-size: 11px; color: #64748B; background: transparent;");
    titulos->addWidget(subtitle);
    cabecalho->addLayout(titulos, 1);

    QVBoxLayout *acoes = new QVBoxLayout;
    acoes->setSpacing(6);
    acoes->setAlignment(Qt::AlignRight);
    atualizadoLabel = new QLabel("Carregando dados...");
    atualizadoLabel->setAlignment(Qt::AlignRight);
    atualizadoLabel->setStyleSheet("font-size: 10px; color: #64748B; background: transparent;");
    acoes->addWidget(atualizadoLabel);

    QPushButton *atualizarBtn = new QPushButton("↻  Atualizar painel");
    atualizarBtn->setCursor(Qt::PointingHandCursor);
    atualizarBtn->setStyleSheet(
        "QPushButton { background: #2563EB; color: white; border: none; border-radius: 8px;"
        " padding: 8px 16px; font-size: 11px; font-weight: 600; }"
        "QPushButton:hover { background: #1D4ED8; }"
        "QPushButton:pressed { background: #1E40AF; }");
    connect(atualizarBtn, &QPushButton::clicked, this, &DashboardWidget::refresh);
    acoes->addWidget(atualizarBtn, 0, Qt::AlignRight);
    cabecalho->addLayout(acoes);
    mainLayout->addLayout(cabecalho);

    // Leitura executiva (insights gerados a partir dos números)
    QFrame *insightsCard = new QFrame;
    insightsCard->setObjectName("insightsCard");
    insightsCard->setStyleSheet(
        "QFrame#insightsCard { background: #EFF6FF; border: 1px solid #BFDBFE; border-radius: 12px; }"
        "QFrame#insightsCard QLabel { border: none; background: transparent; }");
    QVBoxLayout *insightsLayout = new QVBoxLayout(insightsCard);
    insightsLayout->setContentsMargins(16, 10, 16, 10);
    insightsLayout->setSpacing(4);
    QLabel *insightsTitulo = new QLabel("LEITURA EXECUTIVA");
    insightsTitulo->setStyleSheet("font-size: 9px; font-weight: 700; color: #1D4ED8; letter-spacing: 0.8px;");
    insightsLayout->addWidget(insightsTitulo);
    insightsLabel = new QLabel("Aguardando indicadores para gerar a leitura executiva.");
    insightsLabel->setWordWrap(true);
    insightsLabel->setStyleSheet("font-size: 11px; color: #1E3A8A;");
    insightsLayout->addWidget(insightsLabel);
    mainLayout->addWidget(insightsCard);

    // KPIs (4 x 2)
    QGridLayout *kpisLayout = new QGridLayout;
    kpisLayout->setSpacing(14);
    for (int col = 0; col < 4; col++)
        kpisLayout->setColumnStretch(col, 1);

    kpisLayout->addWidget(criarKpi("Receita total", COR_VERDE, &receitaLabel, &receitaDetalhe), 0, 0);
    kpisLayout->addWidget(criarKpi("Despesas totais", COR_VERMELHO, &despesasLabel, &despesasDetalhe), 0, 1);
    kpisLayout->addWidget(criarKpi("Saldo em caixa", COR_AZUL, &saldoLabel, &saldoDetalhe), 0, 2);
    kpisLayout->addWidget(criarKpi("Valor em projetos", COR_ROXO, &pipelineLabel, &pipelineDetalhe), 0, 3);
    kpisLayout->addWidget(criarKpi("Projetos ativos", COR_LARANJA, &projetosAtivosLabel, &projetosAtivosDetalhe), 1, 0);
    kpisLayout->addWidget(criarKpi("Clientes", COR_CIANO, &clientesLabel, &clientesDetalhe), 1, 1);
    kpisLayout->addWidget(criarKpi("Equipe", COR_ROSA, &equipeLabel, &equipeDetalhe), 1, 2);
    kpisLayout->addWidget(criarKpi("Prospecções", COR_SLATE, &prospeccoesLabel, &prospeccoesDetalhe), 1, 3);
    mainLayout->addLayout(kpisLayout);

    financeiroMensalChart = new QChart;
    financeiroAcumuladoChart = new QChart;
    financeiroTipoChart = new QChart;
    financeiroCategoriaChart = new QChart;
    financeiroProjetoChart = new QChart;
    projetosStatusChart = new QChart;
    projetosValorStatusChart = new QChart;
    pipelineChart = new QChart;
    projetosAreaChart = new QChart;
    projetosMesChart = new QChart;
    projetosPrazoChart = new QChart;
    projetosClienteChart = new QChart;
    contratosChart = new QChart;
    horasChart = new QChart;
    colaboradoresCursoChart = new QChart;
    prospeccaoChart = new QChart;

    auto gradeCharts = [](QGridLayout *grade, QWidget *card, int linha, int coluna,
                          int spanLinhas = 1, int spanColunas = 1) {
        grade->addWidget(card, linha, coluna, spanLinhas, spanColunas);
    };

    // ------------------------------------------------------------------
    // Financeiro
    // ------------------------------------------------------------------
    mainLayout->addWidget(criarSecao("Financeiro",
        "Evolução de receitas, despesas e composição dos lançamentos."));

    QGridLayout *gradeFin = new QGridLayout;
    gradeFin->setSpacing(16);
    gradeFin->setColumnStretch(0, 1);
    gradeFin->setColumnStretch(1, 1);

    gradeCharts(gradeFin, criarChartCard(financeiroMensalChart, "Fluxo financeiro mensal",
        "Entradas, saídas e saldo dos últimos 12 meses"), 0, 0, 1, 2);
    gradeCharts(gradeFin, criarChartCard(financeiroAcumuladoChart, "Saldo acumulado",
        "Resultado acumulado no período de 12 meses"), 1, 0, 1, 2);
    gradeCharts(gradeFin, criarChartCard(financeiroTipoChart, "Lançamentos por tipo",
        "Participação de cada tipo no total movimentado"), 2, 0);
    gradeCharts(gradeFin, criarChartCard(financeiroCategoriaChart, "Despesas por categoria",
        "Maiores categorias de saída (top 8)"), 2, 1);
    gradeCharts(gradeFin, criarChartCard(financeiroProjetoChart, "Receitas por projeto",
        "Projetos com maior entrada registrada (top 8)"), 3, 0, 1, 2);
    mainLayout->addLayout(gradeFin);

    // ------------------------------------------------------------------
    // Projetos e contratos
    // ------------------------------------------------------------------
    mainLayout->addWidget(criarSecao("Projetos e Contratos",
        "Volume, distribuição, prazos e valor da carteira de projetos."));

    QGridLayout *gradeProj = new QGridLayout;
    gradeProj->setSpacing(16);
    gradeProj->setColumnStretch(0, 1);
    gradeProj->setColumnStretch(1, 1);

    gradeCharts(gradeProj, criarChartCard(projetosStatusChart, "Projetos por status",
        "Distribuição da carteira por etapa do ciclo de vida"), 0, 0);
    gradeCharts(gradeProj, criarChartCard(projetosValorStatusChart, "Valor por status",
        "Montante financeiro parado em cada etapa (R$)"), 0, 1);
    gradeCharts(gradeProj, criarChartCard(pipelineChart, "Pipeline de projetos",
        "Quantidade de projetos em cada etapa, na ordem do fluxo"), 1, 0);
    gradeCharts(gradeProj, criarChartCard(projetosAreaChart, "Projetos por área de atuação",
        "Áreas temáticas com mais projetos vinculados"), 1, 1);
    gradeCharts(gradeProj, criarChartCard(projetosMesChart, "Projetos criados por mês",
        "Novos projetos registrados nos últimos 12 meses"), 2, 0, 1, 2);
    gradeCharts(gradeProj, criarChartCard(projetosPrazoChart, "Projetos ativos por prazo",
        "Urgência dos projetos pendentes, aprovados ou em andamento"), 3, 0, 1, 2);
    gradeCharts(gradeProj, criarChartCard(projetosClienteChart, "Top clientes por valor",
        "Clientes com maior valor acumulado em projetos (R$)"), 4, 0, 1, 2);
    gradeCharts(gradeProj, criarChartCard(contratosChart, "Contratos por status",
        "Situação atual dos contratos vinculados aos projetos"), 5, 0);
    gradeCharts(gradeProj, criarChartCard(prospeccaoChart, "Prospecções por status",
        "Funil de oportunidades de novos negócios"), 5, 1);
    mainLayout->addLayout(gradeProj);

    // ------------------------------------------------------------------
    // Pessoas e capacidade
    // ------------------------------------------------------------------
    mainLayout->addWidget(criarSecao("Pessoas e Capacidade",
        "Alocação de horas (limite de 480h por colaborador) e perfil da equipe."));

    QGridLayout *gradePessoas = new QGridLayout;
    gradePessoas->setSpacing(16);
    gradePessoas->setColumnStretch(0, 1);
    gradePessoas->setColumnStretch(1, 1);

    gradeCharts(gradePessoas, criarChartCard(horasChart, "Horas alocadas por colaborador",
        "Horas comprometidas x horas disponíveis até o limite de 480h", 340), 0, 0, 1, 2);
    gradeCharts(gradePessoas, criarChartCard(colaboradoresCursoChart, "Colaboradores por curso",
        "Composição da equipe ativa por curso"), 1, 0, 1, 2);
    mainLayout->addLayout(gradePessoas);

    // ------------------------------------------------------------------
    // Projetos recentes
    // ------------------------------------------------------------------
    QFrame *recentCard = new QFrame;
    recentCard->setObjectName("recentCard");
    recentCard->setStyleSheet(
        "QFrame#recentCard { background: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 12px; }"
        "QFrame#recentCard QLabel { border: none; background: transparent; }");
    QVBoxLayout *recentLayout = new QVBoxLayout(recentCard);
    recentLayout->setContentsMargins(14, 12, 14, 12);
    recentLayout->setSpacing(8);

    QLabel *recentTitle = new QLabel("Projetos recentes");
    recentTitle->setStyleSheet("font-size: 12px; font-weight: 600; color: #0F172A;");
    recentLayout->addWidget(recentTitle);

    projetosTable = new QTableWidget;
    projetosTable->setColumnCount(4);
    projetosTable->setHorizontalHeaderLabels({"Título", "Status", "Cliente", "Valor"});
    projetosTable->horizontalHeader()->setStretchLastSection(true);
    projetosTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    projetosTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    projetosTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    projetosTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    projetosTable->verticalHeader()->setVisible(false);
    projetosTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    projetosTable->setSelectionMode(QAbstractItemView::SingleSelection);
    projetosTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    projetosTable->setAlternatingRowColors(true);
    projetosTable->setShowGrid(false);
    projetosTable->setMinimumHeight(190);
    projetosTable->setStyleSheet(
        "QTableWidget { background: transparent; border: none; font-size: 11px; color: #0F172A;"
        " alternate-background-color: #F8FAFC; }"
        "QTableWidget::item { padding: 6px 8px; border: none; }"
        "QTableWidget::item:selected { background: #DBEAFE; color: #0F172A; }"
        "QHeaderView::section { background: #F8FAFC; color: #64748B; border: none;"
        " border-bottom: 1px solid #E2E8F0; padding: 6px 8px; font-size: 10px; font-weight: 600; }");
    recentLayout->addWidget(projetosTable);
    mainLayout->addWidget(recentCard);

    mainLayout->addStretch();
    scroll->setWidget(conteudo);
}

void DashboardWidget::onDataReceived(const QJsonObject &data)
{
    const QJsonObject projetos = data["projetos"].toObject();
    const QJsonArray recentes = projetos["recentes"].toArray();
    projetosTable->setRowCount(recentes.size());
    for (int i = 0; i < recentes.size(); i++) {
        const QJsonObject p = recentes[i].toObject();
        projetosTable->setItem(i, 0, new QTableWidgetItem(p["titulo"].toString()));
        projetosTable->setItem(i, 1, new QTableWidgetItem(formatSnakeCase(p["status"].toString())));
        projetosTable->setItem(i, 2, new QTableWidgetItem(p["cliente"].toString()));
        auto *valorItem = new QTableWidgetItem(formatarMoeda(p["valor"].toDouble()));
        valorItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        projetosTable->setItem(i, 3, valorItem);
    }
    projetosTable->resizeRowsToContents();
}

void DashboardWidget::atualizarInsights(const QJsonObject &resumo)
{
    QStringList linhas;
    const int atrasados = resumo["projetos_atrasados"].toInt();
    const double saldo = resumo["saldo"].toDouble();
    const int ativos = resumo["projetos_ativos"].toInt();
    const double ocupacao = resumo["ocupacao_horas"].toDouble();
    const int prospeccoesAtivas = resumo["prospeccoes_ativas"].toInt();
    const double conversao = resumo["taxa_conversao"].toDouble();
    const int disponiveis = resumo["colaboradores_disponiveis"].toInt();
    const int equipe = resumo["colaboradores"].toInt();

    if (atrasados > 0)
        linhas << QString("⚠ %1 projeto(s) ativo(s) com prazo vencido — priorize a regularização.").arg(atrasados);
    else if (ativos > 0)
        linhas << QString("✔ Nenhum projeto ativo está atrasado (%1 em andamento/pendente).").arg(ativos);

    if (saldo < 0)
        linhas << QString("⚠ Caixa negativo em %1: as saídas superam as entradas.").arg(formatarMoeda(-saldo));
    else
        linhas << QString("✔ Saldo positivo de %1 no acumulado.").arg(formatarMoeda(saldo));

    if (equipe > 0) {
        if (ocupacao >= 85)
            linhas << QString("⚠ Equipe com %1% da capacidade (480h) comprometida.").arg(ocupacao, 0, 'f', 1);
        else
            linhas << QString("✔ %1 de %2 colaborador(es) disponível(is) para novas alocações.")
                          .arg(disponiveis).arg(equipe);
    }

    if (prospeccoesAtivas > 0)
        linhas << QString("◆ %1 prospecção(ões) em aberto com taxa de conversão de %2%.")
                      .arg(prospeccoesAtivas).arg(conversao, 0, 'f', 1);

    insightsLabel->setText(linhas.isEmpty()
        ? "Sem indicadores suficientes para gerar recomendações."
        : linhas.join("\n"));
}

void DashboardWidget::onGraficosReceived(const QJsonObject &data)
{
    const QJsonObject resumo = data["resumo"].toObject();

    receitaLabel->setText(formatarMoedaCompacta(resumo["entradas"].toDouble()));
    receitaDetalhe->setText("Entradas confirmadas");

    despesasLabel->setText(formatarMoedaCompacta(resumo["saidas"].toDouble()));
    despesasDetalhe->setText("Saídas, custos e despesas");

    const double saldo = resumo["saldo"].toDouble();
    saldoLabel->setText(formatarMoedaCompacta(saldo));
    saldoLabel->setStyleSheet(QString("font-size: 21px; font-weight: 700; color: %1;")
                                  .arg(saldo < 0 ? "#EF4444" : "#0F172A"));
    saldoDetalhe->setText(saldo < 0 ? "Resultado negativo" : "Receitas menos despesas");

    pipelineLabel->setText(formatarMoedaCompacta(resumo["valor_pipeline"].toDouble()));
    pipelineDetalhe->setText(QString("Ticket médio %1").arg(formatarMoedaCompacta(resumo["ticket_medio"].toDouble())));

    projetosAtivosLabel->setText(QString::number(resumo["projetos_ativos"].toInt()));
    projetosAtivosDetalhe->setText(QString("%1 no total · %2 atrasado(s)")
                                       .arg(resumo["projetos"].toInt())
                                       .arg(resumo["projetos_atrasados"].toInt()));

    clientesLabel->setText(QString::number(resumo["clientes"].toInt()));
    clientesDetalhe->setText(QString("%1 contrato(s) ativo(s)").arg(resumo["contratos_ativos"].toInt()));

    equipeLabel->setText(QString::number(resumo["colaboradores"].toInt()));
    equipeDetalhe->setText(QString("%1 disponível(is) · %2% ocupado")
                               .arg(resumo["colaboradores_disponiveis"].toInt())
                               .arg(resumo["ocupacao_horas"].toDouble(), 0, 'f', 0));

    prospeccoesLabel->setText(QString::number(resumo["prospeccoes"].toInt()));
    prospeccoesDetalhe->setText(QString("%1 ativa(s) · %2% conversão")
                                    .arg(resumo["prospeccoes_ativas"].toInt())
                                    .arg(resumo["taxa_conversao"].toDouble(), 0, 'f', 1));

    atualizarInsights(resumo);

    popularFinanceiroMensal(data["financeiro_mensal"].toArray());
    popularFinanceiroAcumulado(data["financeiro_mensal"].toArray());
    popularFinanceiroTipo(data["financeiro_por_tipo"].toArray());
    popularFinanceiroCategoria(data["financeiro_por_categoria"].toArray());
    popularFinanceiroProjeto(data["financeiro_por_projeto"].toArray());
    popularProjetosStatus(data["projetos_por_status"].toArray());
    popularProjetosValorStatus(data["projetos_por_status"].toArray());
    popularPipeline(data["projetos_por_status"].toArray());
    popularProjetosArea(data["projetos_por_area"].toArray());
    popularProjetosMes(data["projetos_por_mes"].toArray());
    popularProjetosPrazo(data["projetos_por_prazo"].toArray());
    popularProjetosCliente(data["projetos_por_cliente"].toArray());
    popularContratos(data["contratos_por_status"].toArray());
    popularHoras(data["horas_por_colaborador"].toArray());
    popularCursos(data["colaboradores_por_curso"].toArray());
    popularProspeccoes(data["prospeccoes_por_status"].toArray());

    atualizadoLabel->setText(
        QString("Atualizado em %1").arg(QDateTime::currentDateTime().toString("dd/MM/yyyy HH:mm")));
}

void DashboardWidget::popularFinanceiroMensal(const QJsonArray &itens)
{
    if (itens.isEmpty()) {
        mostrarSemDados(financeiroMensalChart);
        return;
    }

    auto *entradas = new QLineSeries;
    entradas->setName("Entradas");
    entradas->setPen(QPen(COR_VERDE, 2.4));
    entradas->setPointsVisible(true);

    auto *saidas = new QLineSeries;
    saidas->setName("Saídas");
    saidas->setPen(QPen(COR_VERMELHO, 2.4));
    saidas->setPointsVisible(true);

    auto *saldo = new QLineSeries;
    saldo->setName("Saldo");
    saldo->setPen(QPen(COR_AZUL, 2.2, Qt::DashLine));
    saldo->setPointsVisible(true);

    double maximo = 0;
    double minimo = 0;

    for (int i = 0; i < itens.size(); i++) {
        const QJsonObject obj = itens.at(i).toObject();
        const double e = obj["entradas"].toDouble();
        const double s = obj["saidas"].toDouble();
        const double sal = obj["saldo"].toDouble();

        entradas->append(i, e);
        saidas->append(i, s);
        saldo->append(i, sal);
        maximo = qMax(maximo, qMax(e, s));
        minimo = qMin(minimo, qMin(sal, 0.0));
    }

    limparGrafico(financeiroMensalChart);
    financeiroMensalChart->addSeries(entradas);
    financeiroMensalChart->addSeries(saidas);
    financeiroMensalChart->addSeries(saldo);

    auto *eixoX = new QCategoryAxis;
    eixoX->setRange(-0.5, itens.size() - 0.5);
    eixoX->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    eixoX->setLabelsColor(COR_MUTED);
    eixoX->setLabelsFont(fonte(8));
    eixoX->setLabelsAngle(-35);
    eixoX->setLineVisible(false);
    eixoX->setGridLineVisible(false);
    for (int i = 0; i < itens.size(); i++)
        eixoX->append(itens.at(i).toObject()["rotulo"].toString(), i);

    auto *eixoY = new QValueAxis;
    eixoY->setLabelFormat("%.0f");
    eixoY->setRange(minimo < 0 ? minimo * 1.2 : 0, maximo > 0 ? maximo * 1.18 : 100);
    eixoY->setLabelsColor(COR_MUTED);
    eixoY->setLabelsFont(fonte(8));
    eixoY->setLineVisible(false);
    eixoY->setGridLineColor(COR_GRADE);
    eixoY->setMinorGridLineVisible(false);

    financeiroMensalChart->addAxis(eixoX, Qt::AlignBottom);
    financeiroMensalChart->addAxis(eixoY, Qt::AlignLeft);
    for (QLineSeries *serie : { entradas, saidas, saldo }) {
        serie->attachAxis(eixoX);
        serie->attachAxis(eixoY);
    }
    financeiroMensalChart->legend()->setVisible(true);
    financeiroMensalChart->legend()->setAlignment(Qt::AlignBottom);
}

void DashboardWidget::popularFinanceiroAcumulado(const QJsonArray &itens)
{
    if (itens.isEmpty()) {
        mostrarSemDados(financeiroAcumuladoChart);
        return;
    }

    auto *acumulado = new QLineSeries;
    auto *zero = new QLineSeries;
    acumulado->setPen(QPen(COR_AZUL, 2.4));
    zero->setPen(QPen(Qt::transparent));

    double maximo = 0;
    double minimo = 0;

    for (int i = 0; i < itens.size(); i++) {
        const QJsonObject obj = itens.at(i).toObject();
        const double valor = obj["acumulado"].toDouble();
        acumulado->append(i, valor);
        zero->append(i, 0);
        maximo = qMax(maximo, valor);
        minimo = qMin(minimo, valor);
    }

    limparGrafico(financeiroAcumuladoChart);
    auto *area = new QAreaSeries(acumulado, zero);
    area->setBrush(QColor(37, 99, 235, 70));
    area->setPen(QPen(COR_AZUL, 2.2));
    financeiroAcumuladoChart->addSeries(area);

    auto *eixoX = new QCategoryAxis;
    eixoX->setRange(-0.5, itens.size() - 0.5);
    eixoX->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    eixoX->setLabelsColor(COR_MUTED);
    eixoX->setLabelsFont(fonte(8));
    eixoX->setLabelsAngle(-35);
    eixoX->setLineVisible(false);
    eixoX->setGridLineVisible(false);
    for (int i = 0; i < itens.size(); i++)
        eixoX->append(itens.at(i).toObject()["rotulo"].toString(), i);

    auto *eixoY = new QValueAxis;
    eixoY->setLabelFormat("%.0f");
    const double topo = maximo > 0 ? maximo * 1.18 : 100;
    const double base = minimo < 0 ? minimo * 1.2 : 0;
    eixoY->setRange(base, topo > base ? topo : base + 100);
    eixoY->setLabelsColor(COR_MUTED);
    eixoY->setLabelsFont(fonte(8));
    eixoY->setLineVisible(false);
    eixoY->setGridLineColor(COR_GRADE);
    eixoY->setMinorGridLineVisible(false);

    financeiroAcumuladoChart->addAxis(eixoX, Qt::AlignBottom);
    financeiroAcumuladoChart->addAxis(eixoY, Qt::AlignLeft);
    area->attachAxis(eixoX);
    area->attachAxis(eixoY);
    financeiroAcumuladoChart->legend()->setVisible(false);
}

void DashboardWidget::popularFinanceiroTipo(const QJsonArray &itens)
{
    montarDonut(financeiroTipoChart, itens, "valor", true, FormatoValor::Dinheiro);
}

void DashboardWidget::popularFinanceiroCategoria(const QJsonArray &itens)
{
    montarBarrasHorizontais(financeiroCategoriaChart, itens, "valor", QColor(),
                            FormatoValor::Dinheiro, 8);
}

void DashboardWidget::popularFinanceiroProjeto(const QJsonArray &itens)
{
    montarBarrasHorizontais(financeiroProjetoChart, itens, "valor", QColor(),
                            FormatoValor::Dinheiro, 8);
}

void DashboardWidget::popularProjetosStatus(const QJsonArray &itens)
{
    montarDonut(projetosStatusChart, itens, "quantidade", true);
}

void DashboardWidget::popularProjetosValorStatus(const QJsonArray &itens)
{
    montarBarrasHorizontais(projetosValorStatusChart, itens, "valor", QColor(),
                            FormatoValor::Dinheiro, 8);
}

void DashboardWidget::popularPipeline(const QJsonArray &itens)
{
    struct Etapa {
        QString chave;
        QString rotulo;
    };
    static const QList<Etapa> etapas = {
        { "pendente", "Pendente" },
        { "aprovado", "Aprovado" },
        { "em_andamento", "Em andamento" },
        { "concluido", "Concluído" },
        { "reprovado", "Reprovado" },
        { "cancelado", "Cancelado" }
    };

    QHash<QString, double> contagem;
    for (const auto &item : itens) {
        const QJsonObject obj = item.toObject();
        contagem[obj["chave"].toString()] = obj["quantidade"].toDouble();
    }

    limparGrafico(pipelineChart);
    bool algum = false;
    for (const Etapa &etapa : etapas) {
        if (contagem.value(etapa.chave) > 0)
            algum = true;
    }
    if (!algum) {
        mostrarSemDados(pipelineChart);
        return;
    }

    auto *serie = new QHorizontalBarSeries;
    auto *conjunto = new QBarSet("Projetos");
    conjunto->setColor(COR_AZUL);
    conjunto->setBorderColor(Qt::transparent);
    conjunto->setLabelColor(COR_TEXTO);
    conjunto->setLabelFont(fonte(8));
    serie->setLabelsVisible(true);
    serie->setLabelsFormat("@value");

    QStringList rotulos;
    double maximo = 0;
    for (const Etapa &etapa : etapas) {
        const double valor = contagem.value(etapa.chave);
        *conjunto << valor;
        rotulos << etapa.rotulo;
        maximo = qMax(maximo, valor);
    }
    serie->append(conjunto);
    serie->setBarWidth(0.62);
    pipelineChart->addSeries(serie);

    auto *eixoY = criarEixoCategoria(rotulos);
    auto *eixoX = criarEixoValor(maximo);
    pipelineChart->addAxis(eixoY, Qt::AlignLeft);
    pipelineChart->addAxis(eixoX, Qt::AlignBottom);
    serie->attachAxis(eixoY);
    serie->attachAxis(eixoX);
    pipelineChart->legend()->setVisible(false);
}

void DashboardWidget::popularProjetosArea(const QJsonArray &itens)
{
    montarBarrasHorizontais(projetosAreaChart, itens, "quantidade", QColor(),
                            FormatoValor::Contagem, 10);
}

void DashboardWidget::popularProjetosMes(const QJsonArray &itens)
{
    QStringList rotulos;
    QList<double> quantidades;
    double maximo = 0;

    for (const auto &item : itens) {
        const QJsonObject obj = item.toObject();
        rotulos << obj["rotulo"].toString();
        const double quantidade = obj["quantidade"].toDouble();
        quantidades << quantidade;
        maximo = qMax(maximo, quantidade);
    }

    bool algum = false;
    for (double q : quantidades)
        algum = algum || q > 0;
    if (!algum) {
        mostrarSemDados(projetosMesChart);
        return;
    }

    limparGrafico(projetosMesChart);
    auto *serie = new QBarSeries;
    auto *conjunto = new QBarSet("Projetos criados");
    conjunto->setColor(COR_AZUL);
    conjunto->setBorderColor(Qt::transparent);
    serie->setLabelsVisible(true);
    serie->setLabelsFormat("@value");
    conjunto->setLabelColor(COR_TEXTO);
    conjunto->setLabelFont(fonte(8));
    for (double quantidade : quantidades)
        *conjunto << quantidade;
    serie->append(conjunto);
    serie->setBarWidth(0.55);
    projetosMesChart->addSeries(serie);

    auto *eixoX = criarEixoCategoria(rotulos, -35);
    auto *eixoY = criarEixoValor(maximo);
    projetosMesChart->addAxis(eixoX, Qt::AlignBottom);
    projetosMesChart->addAxis(eixoY, Qt::AlignLeft);
    serie->attachAxis(eixoX);
    serie->attachAxis(eixoY);
    projetosMesChart->legend()->setVisible(false);
}

void DashboardWidget::popularProjetosPrazo(const QJsonArray &itens)
{
    montarBarrasVerticais(projetosPrazoChart, itens, "quantidade", QColor(), true, true);
}

void DashboardWidget::popularProjetosCliente(const QJsonArray &itens)
{
    montarBarrasHorizontais(projetosClienteChart, itens, "valor", QColor(),
                            FormatoValor::Dinheiro, 8);
}

void DashboardWidget::popularContratos(const QJsonArray &itens)
{
    montarBarrasVerticais(contratosChart, itens, "quantidade", QColor(), true, true);
}

void DashboardWidget::popularHoras(const QJsonArray &itens)
{
    QStringList rotulos;
    QList<double> alocadas;
    QList<double> disponiveis;
    double maximoTotal = 0;

    for (const auto &item : itens) {
        const QJsonObject obj = item.toObject();
        const double h = obj["valor"].toDouble();
        const double d = obj["disponivel"].toDouble();
        rotulos << encurtar(obj["chave"].toString(), 26);
        alocadas << h;
        disponiveis << d;
        maximoTotal = qMax(maximoTotal, h + d);
    }

    if (rotulos.isEmpty()) {
        mostrarSemDados(horasChart);
        return;
    }

    limparGrafico(horasChart);
    auto *serie = new QHorizontalStackedBarSeries;
    auto *conjAlocadas = new QBarSet("Alocadas");
    conjAlocadas->setColor(COR_AZUL);
    conjAlocadas->setBorderColor(Qt::transparent);
    auto *conjDisponiveis = new QBarSet("Disponíveis");
    conjDisponiveis->setColor(QColor("#E2E8F0"));
    conjDisponiveis->setBorderColor(Qt::transparent);

    for (int i = 0; i < rotulos.size(); i++) {
        *conjAlocadas << alocadas[i];
        *conjDisponiveis << disponiveis[i];
    }

    serie->append(conjAlocadas);
    serie->append(conjDisponiveis);
    serie->setBarWidth(0.62);
    horasChart->addSeries(serie);

    auto *eixoY = criarEixoCategoria(rotulos);
    auto *eixoX = criarEixoValor(maximoTotal, 0);
    horasChart->addAxis(eixoY, Qt::AlignLeft);
    horasChart->addAxis(eixoX, Qt::AlignBottom);
    serie->attachAxis(eixoY);
    serie->attachAxis(eixoX);
    horasChart->legend()->setVisible(true);
    horasChart->legend()->setAlignment(Qt::AlignBottom);
}

void DashboardWidget::popularCursos(const QJsonArray &itens)
{
    montarDonut(colaboradoresCursoChart, itens, "quantidade", false, FormatoValor::Contagem, 7);
}

void DashboardWidget::popularProspeccoes(const QJsonArray &itens)
{
    montarDonut(prospeccaoChart, itens, "quantidade", true);
}
