#include "connection.h"
#include "mainwindow.h"
#include "employes/src/logindialog.h"

#include <QApplication>
#include <QDir>
#include <QEventLoop>
#include <QFontDatabase>
#include <QMessageBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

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

    if (!connected) {
        QMessageBox::critical(nullptr, QObject::tr("Oracle indisponible"),
                              QObject::tr("La connexion Oracle est requise pour le login employé."));
        return 1;
    }

    const QDir polices(":/employes/fonts");
    for (const auto &fichier : polices.entryList({"*.ttf"}, QDir::Files))
        QFontDatabase::addApplicationFont(polices.filePath(fichier));

    app.setQuitOnLastWindowClosed(false);
    bool seReconnecter;
    do {
        seReconnecter = false;
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) return 0;

        const Employe employe = login.employeConnecte();
        QString erreur;
        if (!Employe::changerPresence(employe.id, true, &erreur)) {
            QMessageBox::critical(nullptr, QObject::tr("Présence"), erreur);
            return 1;
        }

        {
            MainWindow fenetre;
            fenetre.definirSession(employe);
            QEventLoop session;
            QObject::connect(&app, &QApplication::lastWindowClosed, &session, &QEventLoop::quit);
            QObject::connect(&fenetre, &MainWindow::deconnexionDemandee, &session, [&] {
                seReconnecter = true;
                fenetre.close();
            });
            fenetre.showMaximized();
            session.exec();
        }
        if (!Employe::changerPresence(employe.id, false, &erreur))
            QMessageBox::warning(nullptr, QObject::tr("Présence"), erreur);
    } while (seReconnecter);
    return 0;
}
