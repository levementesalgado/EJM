#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include "mainwindow.h"
#include "loginwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("EJM");
    app.setApplicationVersion("0.1.0");
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette p;
    p.setColor(QPalette::Window, QColor(236, 233, 216));
    p.setColor(QPalette::WindowText, Qt::black);
    p.setColor(QPalette::Base, Qt::white);
    p.setColor(QPalette::AlternateBase, QColor(241, 239, 226));
    p.setColor(QPalette::ToolTipBase, Qt::white);
    p.setColor(QPalette::ToolTipText, Qt::black);
    p.setColor(QPalette::Text, Qt::black);
    p.setColor(QPalette::Button, QColor(236, 233, 216));
    p.setColor(QPalette::ButtonText, Qt::black);
    p.setColor(QPalette::BrightText, Qt::red);
    p.setColor(QPalette::Link, QColor(42, 86, 165));
    p.setColor(QPalette::Highlight, QColor(49, 106, 197));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));
    app.setPalette(p);

    app.setStyleSheet(R"(
        QMessageBox {
            background: #ECE9D8;
        }
        QMessageBox QLabel {
            color: #000;
            font-size: 11px;
            font-family: Tahoma;
        }
        QMessageBox QPushButton {
            min-width: 75px;
            min-height: 23px;
        }
        QDialog {
            background: #ECE9D8;
        }
    )");

    LoginWindow loginWindow;

    if (loginWindow.exec() == QDialog::Accepted) {
        MainWindow mainWindow(loginWindow.getAuthToken(), loginWindow.getUserInfo());
        mainWindow.show();
        return app.exec();
    }

    return 0;
}
