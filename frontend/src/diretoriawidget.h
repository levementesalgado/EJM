#ifndef DIRETORIAWIDGET_H
#define DIRETORIAWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "api_client.h"

class DiretoriaWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DiretoriaWidget(ApiClient *client, QWidget *parent = nullptr);

    void definirPermissaoAdministrar(bool permitido);

public slots:
    void refresh();

private slots:
    void onNovaDiretoria();
    void onDataReceived(const QJsonDocument &data);
    void onDiretoriaCreated(const QJsonObject &data);

private:
    void setupUI();
    void populateTable(const QJsonArray &diretorias);
    void abrirDialogoNovaDiretoria();

    ApiClient *apiClient;
    QTableWidget *table;
    QPushButton *novoBtn;
    QJsonArray allDiretorias;
    bool carregando;
    bool podeAdministrar;
};

#endif // DIRETORIAWIDGET_H
