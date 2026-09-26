#include "api_client.h"
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>

static const int RequestTypeAttr = QNetworkRequest::User;

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
    , networkManager(new QNetworkAccessManager(this))
    , baseUrl("http://localhost:3000/api/v1")
{
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &ApiClient::handleReply);
}

ApiClient::~ApiClient() {}

void ApiClient::setBaseUrl(const QString &url) { baseUrl = url; }
void ApiClient::setAuthToken(const QString &token) { authToken = token; }
QString ApiClient::getAuthToken() const { return authToken; }

void ApiClient::login(const QString &ra, const QString &senha)
{
    QJsonObject data;
    data["ra"] = ra;
    data["senha"] = senha;

    QNetworkRequest request(QUrl(baseUrl + "/auth/login"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Login);
    networkManager->post(request, QJsonDocument(data).toJson());
}

void ApiClient::getDashboard()
{
    QNetworkRequest request(QUrl(baseUrl + "/dashboard"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Dashboard);
    networkManager->get(request);
}

void ApiClient::getDiretorias()
{
    QNetworkRequest request(QUrl(baseUrl + "/diretorias"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Diretorias);
    networkManager->get(request);
}

void ApiClient::getColaboradores()
{
    QNetworkRequest request(QUrl(baseUrl + "/colaboradores"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Colaboradores);
    networkManager->get(request);
}

void ApiClient::getClientes()
{
    QNetworkRequest request(QUrl(baseUrl + "/clientes"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Clientes);
    networkManager->get(request);
}

void ApiClient::getProjetos()
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Projetos);
    networkManager->get(request);
}

void ApiClient::getProspeccoes()
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Prospeccoes);
    networkManager->get(request);
}

void ApiClient::aprovarProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/aprovar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), ProjetosAction);
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::reprovarProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/reprovar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), ProjetosAction);
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::iniciarProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/iniciar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), ProjetosAction);
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::concluirProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/concluir"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), ProjetosAction);
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::analisarProspeccao(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes/" + QString::number(id) + "/analisar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Prospeccoes);
    networkManager->sendCustomRequest(request, "POST", "");
}

void ApiClient::converterProspeccao(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes/" + QString::number(id) + "/converter"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Prospeccoes);
    networkManager->sendCustomRequest(request, "POST", "");
}

void ApiClient::perderProspeccao(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes/" + QString::number(id) + "/perder"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Prospeccoes);
    networkManager->sendCustomRequest(request, "POST", "");
}

void ApiClient::handleReply(QNetworkReply *reply)
{
    QByteArray responseData = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(responseData);

    int type = reply->request().attribute(
        static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Generic).toInt();

    if (reply->error() == QNetworkReply::NoError) {
        switch (type) {
        case Login: {
            QJsonObject json = doc.object();
            bool success = !json.contains("error");
            emit loginResponse(json, success);
            break;
        }
        case Dashboard:
            emit dashboardReceived(doc.object());
            break;
        case Projetos:
        case ProjetosAction:
            emit projetosReceived(doc);
            break;
        case Clientes:
            emit clientesReceived(doc);
            break;
        case Colaboradores:
            emit colaboradoresReceived(doc);
            break;
        case Diretorias:
            emit diretoriasReceived(doc);
            break;
        case Prospeccoes:
            emit prospeccoesReceived(doc);
            break;
        default:
            break;
        }
    } else {
        emit errorOccurred(reply->errorString());
    }

    reply->deleteLater();
    emit requestFinished();
}
