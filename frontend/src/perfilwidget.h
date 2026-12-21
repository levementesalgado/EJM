#ifndef PERFILWIDGET_H
#define PERFILWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QJsonObject>
#include "api_client.h"

class PerfilWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PerfilWidget(ApiClient *client, QWidget *parent = nullptr);

    void setUsuario(const QJsonObject &user);

public slots:
    void refresh();

private slots:
    void onSalvarDados();
    void onTrocarSenha();
    void onPerfilRecebido(const QJsonObject &data);
    void onPerfilAtualizado(const QJsonObject &data);

private:
    void setupUI();
    void preencher(const QJsonObject &user);
    void atualizarPermissoes(const QString &cargo);

    ApiClient *apiClient;
    QJsonObject usuario;

    QLabel *cabecalhoNome;
    QLabel *cabecalhoDetalhe;
    QLineEdit *nomeInput;
    QLineEdit *cursoInput;
    QLineEdit *disponibilidadeInput;
    QSpinBox *idadeInput;
    QLineEdit *senhaInput;
    QLineEdit *confirmarInput;
    QLabel *permissoesLabel;
    QPushButton *salvarBtn;
    QPushButton *senhaBtn;
};

#endif // PERFILWIDGET_H
