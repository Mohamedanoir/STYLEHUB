#include "connection.h"
#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QStatusBar>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincrypt.h>
#endif

static QJsonObject identifiantsOracleLocaux()
{
#ifdef Q_OS_WIN
    QFile fichier(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                  + "/oracle.dpapi");
    if (!fichier.open(QIODevice::ReadOnly) || fichier.size() > 16384)
        return {};

    QByteArray contenu = fichier.readAll();
    DATA_BLOB chiffre{static_cast<DWORD>(contenu.size()),
                      reinterpret_cast<BYTE *>(contenu.data())};
    DATA_BLOB clair{};
    if (!CryptUnprotectData(&chiffre, nullptr, nullptr, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &clair))
        return {};

    const auto document = QJsonDocument::fromJson(
        QByteArray::fromRawData(reinterpret_cast<const char *>(clair.pbData), clair.cbData));
    SecureZeroMemory(clair.pbData, clair.cbData);
    LocalFree(clair.pbData);
    return document.object();
#else
    return {};
#endif
}


int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("HighFashionWorkshop");
    app.setOrganizationName("FashioNova");

    QString username = qEnvironmentVariable("FASHIONOVA_DB_USER").trimmed();
    QString password = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
    if (username.isEmpty() && password.isEmpty()) {
        const QJsonObject identifiants = identifiantsOracleLocaux();
        username = identifiants.value("user").toString();
        password = identifiants.value("password").toString();
    }
    const bool connected = !username.isEmpty() && !password.isEmpty()
        && Connection::createInstance().createConnect(username, password);

    MainWindow w;
    if (!connected)
        w.statusBar()->showMessage(QStringLiteral("Mode aperçu : Oracle déconnecté."));
    w.showMaximized();
    return app.exec();
}
