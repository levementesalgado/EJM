#include "api_client.h"
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>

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
    networkManager->post(request, QJsonDocument(data).toJson());
}

void ApiClient::getDashboard()
{
    QNetworkRequest request(QUrl(baseUrl + "/dashboard"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->get(request);
}

void ApiClient::getDiretorias()
{
    QNetworkRequest request(QUrl(baseUrl + "/diretorias"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->get(request);
}

void ApiClient::getColaboradores()
{
    QNetworkRequest request(QUrl(baseUrl + "/colaboradores"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->get(request);
}

void ApiClient::getClientes()
{
    QNetworkRequest request(QUrl(baseUrl + "/clientes"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->get(request);
}

void ApiClient::getProjetos()
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->get(request);
}

void ApiClient::getProspeccoes()
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes"));
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->get(request);
}

void ApiClient::aprovarProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/aprovar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::reprovarProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/reprovar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::iniciarProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/iniciar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::concluirProjeto(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/projetos/" + QString::number(id) + "/concluir"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->sendCustomRequest(request, "PATCH", "");
}

void ApiClient::analisarProspeccao(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes/" + QString::number(id) + "/analisar"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->sendCustomRequest(request, "POST", "");
}

void ApiClient::converterProspeccao(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes/" + QString::number(id) + "/converter"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->sendCustomRequest(request, "POST", "");
}

void ApiClient::perderProspeccao(int id)
{
    QNetworkRequest request(QUrl(baseUrl + "/prospeccoes/" + QString::number(id) + "/perder"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty()) request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    networkManager->sendCustomRequest(request, "POST", "");
}

void ApiClient::handleReply(QNetworkReply *reply)
{
    QByteArray responseData = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(responseData);
    QJsonObject json = doc.object();
    QString url = reply->url().toString();

    if (reply->error() == QNetworkReply::NoError) {
        if (url.contains("/auth/login")) {
            bool success = !json.contains("error");
            emit loginResponse(json, success);
        } else if (url.contains("/dashboard")) {
            emit dashboardReceived(json);
        } else if (url.contains("/projetos")) {
            emit projetosReceived(json);
        } else if (url.contains("/clientes")) {
            emit clientesReceived(json);
        } else if (url.contains("/colaboradores")) {
            emit colaboradoresReceived(json);
        } else if (url.contains("/diretorias")) {
            emit diretoriasReceived(json);
        } else if (url.contains("/prospeccoes")) {
            emit prospeccoesReceived(json);
        }
    } else {
        emit errorOccurred(reply->errorString());
    }

    reply->deleteLater();
    emit requestFinished();
}
