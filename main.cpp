#include "connection.h"
#include "mainwindow.h"

#include <QApplication>
#include <QStatusBar>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("HighFashionWorkshop");
    app.setOrganizationName("FashioNova");

    const QString username = qEnvironmentVariable("FASHIONOVA_DB_USER").trimmed();
    const QString password = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
    const bool connected = !username.isEmpty() && !password.isEmpty()
        && Connection::createInstance().createConnect(username, password);

    MainWindow w;
    if (!connected)
        w.statusBar()->showMessage(QStringLiteral("Mode aperçu : Oracle déconnecté."));
    w.show();
    return app.exec();
}
