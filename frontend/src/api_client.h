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
    void projetosReceived(const QJsonObject &data);
    void clientesReceived(const QJsonObject &data);
    void colaboradoresReceived(const QJsonObject &data);
    void diretoriasReceived(const QJsonObject &data);
    void prospeccoesReceived(const QJsonObject &data);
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
