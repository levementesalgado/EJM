#include "api_client.h"
#include <QNetworkRequest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>

static const int RequestTypeAttr = QNetworkRequest::User;

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
    , networkManager(new QNetworkAccessManager(this))
    , baseUrl(qEnvironmentVariable("EJM_API_URL", "http://localhost:3000/api/v1"))
{
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &ApiClient::handleReply);
}

ApiClient::~ApiClient() {}

void ApiClient::setBaseUrl(const QString &url) { baseUrl = url; }
void ApiClient::setAuthToken(const QString &token) { authToken = token; }
QString ApiClient::getAuthToken() const { return authToken; }

QNetworkRequest ApiClient::criarRequest(const QString &caminho, RequestType tipo) const
{
    QNetworkRequest request(QUrl(baseUrl + "/" + caminho));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!authToken.isEmpty())
        request.setRawHeader("Authorization", ("Bearer " + authToken).toUtf8());
    request.setAttribute(static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), tipo);
    return request;
}

void ApiClient::post(const QString &caminho, const QJsonObject &dados, RequestType tipo)
{
    networkManager->post(criarRequest(caminho, tipo), QJsonDocument(dados).toJson());
}

void ApiClient::patch(const QString &caminho, RequestType tipo)
{
    networkManager->sendCustomRequest(criarRequest(caminho, tipo), "PATCH", "");
}

void ApiClient::login(const QString &ra, const QString &senha)
{
    QJsonObject data;
    data["ra"] = ra;
    data["senha"] = senha;
    post("auth/login", data, Login);
}

void ApiClient::getDashboard()
{
    networkManager->get(criarRequest("dashboard", Dashboard));
}

void ApiClient::getDiretorias()
{
    networkManager->get(criarRequest("diretorias", Diretorias));
}

void ApiClient::getColaboradores()
{
    networkManager->get(criarRequest("colaboradores", Colaboradores));
}

void ApiClient::getClientes()
{
    networkManager->get(criarRequest("clientes", Clientes));
}

void ApiClient::getProjetos()
{
    networkManager->get(criarRequest("projetos", Projetos));
}

void ApiClient::getProspeccoes()
{
    networkManager->get(criarRequest("prospeccoes", Prospeccoes));
}

void ApiClient::criarCliente(const QJsonObject &dados)
{
    QJsonObject corpo;
    corpo["cliente"] = dados;
    post("clientes", corpo, ClienteCreate);
}

void ApiClient::criarColaborador(const QJsonObject &dados)
{
    QJsonObject corpo;
    corpo["colaborador"] = dados;
    post("colaboradores", corpo, ColaboradorCreate);
}

void ApiClient::criarProjeto(const QJsonObject &dados)
{
    QJsonObject corpo;
    corpo["projeto"] = dados;
    post("projetos", corpo, ProjetoCreate);
}

void ApiClient::atualizarRegistro(const QString &caminho, const QJsonObject &dados)
{
    networkManager->put(criarRequest(caminho, RegistroUpdate), QJsonDocument(dados).toJson());
}

void ApiClient::aprovarProjeto(int id) { patch("projetos/" + QString::number(id) + "/aprovar", ProjetosAction); }

void ApiClient::reprovarProjeto(int id, const QString &motivo)
{
    QJsonObject corpo;
    corpo["motivo"] = motivo;

    networkManager->sendCustomRequest(
        criarRequest("projetos/" + QString::number(id) + "/reprovar", ProjetosAction),
        "PATCH",
        QJsonDocument(corpo).toJson());
}

void ApiClient::iniciarProjeto(int id) { patch("projetos/" + QString::number(id) + "/iniciar", ProjetosAction); }
void ApiClient::concluirProjeto(int id) { patch("projetos/" + QString::number(id) + "/concluir", ProjetosAction); }

void ApiClient::analisarProspeccao(int id) { post("prospeccoes/" + QString::number(id) + "/analisar", {}, Prospeccoes); }
void ApiClient::converterProspeccao(int id) { post("prospeccoes/" + QString::number(id) + "/converter", {}, Prospeccoes); }
void ApiClient::perderProspeccao(int id) { post("prospeccoes/" + QString::number(id) + "/perder", {}, Prospeccoes); }

QString ApiClient::mensagemDeErro(QNetworkReply *reply, const QJsonDocument &doc) const
{
    if (doc.isObject()) {
        const QJsonObject obj = doc.object();
        if (obj.contains("error"))
            return obj.value("error").toString();

        if (obj.contains("errors")) {
            const QJsonArray erros = obj.value("errors").toArray();
            QStringList lista;
            for (const auto &e : erros)
                lista << e.toString();
            if (!lista.isEmpty())
                return lista.join("\n");
        }
    }

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status > 0)
        return QString("Erro %1: %2").arg(status).arg(reply->errorString());

    return reply->errorString();
}

void ApiClient::handleReply(QNetworkReply *reply)
{
    const QByteArray responseData = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(responseData);

    const int type = reply->request().attribute(
        static_cast<QNetworkRequest::Attribute>(RequestTypeAttr), Generic).toInt();

    if (reply->error() == QNetworkReply::NoError) {
        switch (type) {
        case Login: {
            const QJsonObject json = doc.object();
            const bool success = !json.contains("error");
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
        case ProjetoCreate:
            emit projetoCreated(doc.object());
            break;
        case Clientes:
            emit clientesReceived(doc);
            break;
        case ClienteCreate:
            emit clienteCreated(doc.object());
            break;
        case Colaboradores:
            emit colaboradoresReceived(doc);
            break;
        case ColaboradorCreate:
            emit colaboradorCreated(doc.object());
            break;
        case Diretorias:
            emit diretoriasReceived(doc);
            break;
        case Prospeccoes:
            emit prospeccoesReceived(doc);
            break;
        case RegistroUpdate: {
            const QStringList partes = reply->url().path().split('/', Qt::SkipEmptyParts);
            if (partes.size() >= 2)
                emit registroAtualizado(partes.at(partes.size() - 2));
            break;
        }
        default:
            break;
        }
    } else {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        emit errorOccurred(mensagemDeErro(reply, doc));
        if (status == 401)
            emit authExpired();
    }

    reply->deleteLater();
    emit requestFinished();
}
