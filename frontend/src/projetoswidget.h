#ifndef PROJETOSWIDGET_H
#define PROJETOSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "api_client.h"

class ProjetosWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProjetosWidget(ApiClient *client, QWidget *parent = nullptr);

    void definirPermissaoGerenciar(bool permitido);

public slots:
    void refresh();

private slots:
    void onNovoProjeto();
    void onAprovar();
    void onReprovar();
    void onIniciar();
    void onConcluir();
    void onDataReceived(const QJsonDocument &data);
    void onClientesReceived(const QJsonDocument &data);
    void onProjetoCreated(const QJsonObject &data);
    void onRegistroAtualizado(const QString &recurso);
    void onFilterChanged();
    void onItemChanged(QTableWidgetItem *item);

private:
    void setupUI();
    void populateTable(const QJsonArray &projetos);
    void applyFilter();
    void abrirDialogoNovoProjeto();
    int idSelecionado() const;

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
    QComboBox *statusFilter;
    QPushButton *aprovarBtn;
    QPushButton *reprovarBtn;
    QPushButton *iniciarBtn;
    QPushButton *concluirBtn;
    QJsonArray allProjetos;
    QJsonArray allClientes;
    bool carregando;
};

#endif // PROJETOSWIDGET_H
