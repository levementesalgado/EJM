#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QJsonObject>
#include "api_client.h"

class LoginWindow : public QDialog
{
    Q_OBJECT

public:
    LoginWindow(QWidget *parent = nullptr);
    ~LoginWindow();
    QJsonObject getUserInfo() const;
    QString getAuthToken() const;

signals:
    void loginSuccess(const QString &token);

private slots:
    void attemptLogin();

private:
    void setupUI();

    QLineEdit *raInput;
    QLineEdit *senhaInput;
    QLabel *erroLabel;
    QPushButton *loginButton;
    ApiClient *apiClient;
    QJsonObject userInfo;
    QString authToken;
};

#endif // LOGINWINDOW_H
