#ifndef COLABORADORESWIDGET_H
#define COLABORADORESWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "api_client.h"

class ColaboradoresWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ColaboradoresWidget(ApiClient *client, QWidget *parent = nullptr);

    void definirPermissaoCadastrar(bool permitido);

public slots:
    void refresh();

private slots:
    void onNovoColaborador();
    void onDataReceived(const QJsonDocument &data);
    void onColaboradorCreated(const QJsonObject &data);
    void onRegistroAtualizado(const QString &recurso);
    void onFilterChanged();
    void onItemChanged(QTableWidgetItem *item);

private:
    void setupUI();
    void populateTable(const QJsonArray &colaboradores);
    void applyFilter();
    void abrirDialogoNovoColaborador();

    ApiClient *apiClient;
    QTableWidget *table;
    QLineEdit *searchInput;
    QPushButton *novoBtn;
    QJsonArray allColaboradores;
    bool carregando;
};

#endif // COLABORADORESWIDGET_H
