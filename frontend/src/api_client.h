#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>

class ApiClient : public QObject
{
    Q_OBJECT

public:
    enum RequestType {
        Login = 0,
        Dashboard,
        Projetos,
        Clientes,
        Colaboradores,
        Diretorias,
        Prospeccoes,
        ProjetosAction,
        ClienteCreate,
        ColaboradorCreate,
        ProjetoCreate,
        Contratos,
        ContratoCreate,
        Financeiros,
        FinanceiroCreate,
        DiretoriaCreate,
        RastrearNoticias,
        Graficos,
        Inteligencia,
        Perfil,
        PerfilUpdate,
        RegistroUpdate,
        Generic
    };

    explicit ApiClient(QObject *parent = nullptr);
    ~ApiClient();

    void setBaseUrl(const QString &url);
    void setAuthToken(const QString &token);
    QString getAuthToken() const;

    void login(const QString &ra, const QString &senha);
    void getDashboard();
    void getDiretorias();
    void getColaboradores();
    void getClientes();
    void getProjetos();
    void getProspeccoes();
    void getContratos();
    void getFinanceiros();
    void getGraficos();
    void getInteligencia();
    void getPerfil();

    void criarCliente(const QJsonObject &dados);
    void criarColaborador(const QJsonObject &dados);
    void criarProjeto(const QJsonObject &dados);
    void criarContrato(const QJsonObject &dados);
    void criarFinanceiro(const QJsonObject &dados);
    void criarDiretoria(const QJsonObject &dados);
    void atualizarPerfil(const QJsonObject &dados);

    // Atualiza um recurso existente. Ex.: atualizarRegistro("clientes/3", {{"cliente", {...}}})
    void atualizarRegistro(const QString &caminho, const QJsonObject &dados);

    void aprovarProjeto(int id);
    void reprovarProjeto(int id, const QString &motivo = QString());
    void iniciarProjeto(int id);
    void concluirProjeto(int id);

    void analisarProspeccao(int id);
    void rastrearNoticias(int id);
    void converterProspeccao(int id);
    void perderProspeccao(int id);

signals:
    void loginResponse(const QJsonObject &response, bool success);
    void dashboardReceived(const QJsonObject &data);
    void projetosReceived(const QJsonDocument &data);
    void clientesReceived(const QJsonDocument &data);
    void colaboradoresReceived(const QJsonDocument &data);
    void diretoriasReceived(const QJsonDocument &data);
    void prospeccoesReceived(const QJsonDocument &data);
    void contratosReceived(const QJsonDocument &data);
    void financeirosReceived(const QJsonObject &data);
    void prospeccaoRastreada(const QJsonObject &data);
    void prospeccaoAtualizada();
    void graficosReceived(const QJsonObject &data);
    void inteligenciaReceived(const QJsonObject &data);
    void perfilReceived(const QJsonObject &data);
    void perfilAtualizado(const QJsonObject &data);

    void clienteCreated(const QJsonObject &data);
    void colaboradorCreated(const QJsonObject &data);
    void projetoCreated(const QJsonObject &data);
    void contratoCreated(const QJsonObject &data);
    void financeiroCreated(const QJsonObject &data);
    void diretoriaCreated(const QJsonObject &data);

    // Emitido após um PUT/PATCH bem-sucedido; `recurso` é o plural da rota
    // (ex.: "clientes"), para a tela saber o que recarregar.
    void registroAtualizado(const QString &recurso);

    void errorOccurred(const QString &error);
    void authExpired();
    void requestFinished();

private slots:
    void handleReply(QNetworkReply *reply);

private:
    void post(const QString &caminho, const QJsonObject &dados, RequestType tipo);
    void patch(const QString &caminho, RequestType tipo);
    QNetworkRequest criarRequest(const QString &caminho, RequestType tipo) const;
    QString mensagemDeErro(QNetworkReply *reply, const QJsonDocument &doc) const;

    QNetworkAccessManager *networkManager;
    QString baseUrl;
    QString authToken;
};

#endif // API_CLIENT_H
