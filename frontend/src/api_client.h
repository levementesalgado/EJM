#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>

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

    void aprovarProjeto(int id);
    void reprovarProjeto(int id);
    void iniciarProjeto(int id);
    void concluirProjeto(int id);

    void analisarProspeccao(int id);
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
    void errorOccurred(const QString &error);
    void requestFinished();

private slots:
    void handleReply(QNetworkReply *reply);

private:
    QNetworkAccessManager *networkManager;
    QString baseUrl;
    QString authToken;
};

#endif // API_CLIENT_H
