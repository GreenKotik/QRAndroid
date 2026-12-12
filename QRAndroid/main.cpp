#include "mainwindow.h"
#include <QApplication>
#include <QUrl>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    // Проверяем, было ли приложение запущено по URI
    QStringList args = a.arguments();
    for (const QString &arg : args) {
        if (arg.startsWith("voiceqr://")) {
            QUrl url(arg);
            w.handleUri(url);
            break;
        }
    }

    return a.exec();
}
