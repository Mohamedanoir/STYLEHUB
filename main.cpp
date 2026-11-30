#include "connection.h"
#include "mainwindow.h"
#include "employes/src/logindialog.h"

#include <QApplication>
#include <QInputDialog>
#include <QLineEdit>
#include <QSettings>
#include "machines/src/machine.h"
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
    if (username.isEmpty()) username = QStringLiteral("fashionova_user");
    QString password = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
    if (password.isEmpty()) {
        const QJsonObject identifiants = identifiantsOracleLocaux();
        if (identifiants.value("user").toString().compare(username, Qt::CaseInsensitive) == 0)
            password = identifiants.value("password").toString();
    }
    QSettings configuration;
    QString dsn = qEnvironmentVariable("FASHIONOVA_ORACLE_DSN").trimmed();
    if (dsn.isEmpty()) {
        bool accepte = false;
        dsn = QInputDialog::getText(nullptr, QObject::tr("Base Oracle commune"),
            QObject::tr("Nom de la source ODBC 64 bits :"), QLineEdit::Normal,
            configuration.value("oracle/dsn", "FASHIONOVA_XE").toString(), &accepte).trimmed();
        if (!accepte || dsn.isEmpty()) return 0;
    }
    if (username.isEmpty()) username = QStringLiteral("fashionova_user");
    if (password.isEmpty()) {
        bool accepte = false;
        password = QInputDialog::getText(nullptr, QObject::tr("Connexion Oracle commune"),
            QObject::tr("Mot de passe Oracle de %1 (source : %2) :").arg(username, dsn),
            QLineEdit::Password, QString(), &accepte);
        if (!accepte || password.isEmpty()) return 0;
    }
    QString erreurOracle;
    if (!Connection::createInstance().createConnect(username, password, &erreurOracle, dsn)) {
        QMessageBox::critical(nullptr, QObject::tr("Oracle indisponible"),
            QObject::tr("Source ODBC : %1\nCompte Oracle : %2\n\n%3").arg(dsn, username, erreurOracle));
        return 1;
    }
    configuration.setValue("oracle/dsn", dsn);
    QString erreurMachines;
    if (!MachinesDatabase::open(&erreurMachines)) {
        QMessageBox::critical(nullptr, QObject::tr("Préparation du module Machines"), erreurMachines);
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
