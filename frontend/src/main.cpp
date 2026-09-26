#include <QApplication>
#include "mainwindow.h"
#include "loginwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("EJM");
    app.setApplicationVersion("0.1.0");

    LoginWindow loginWindow;

    if (loginWindow.exec() == QDialog::Accepted) {
        MainWindow mainWindow(loginWindow.getAuthToken(), loginWindow.getUserInfo());
        mainWindow.show();
        return app.exec();
    }

    return 0;
}
