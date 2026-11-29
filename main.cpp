#include "connection.h"
#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSet>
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

    QString username = qEnvironmentVariable("FASHIONOVA_DB_USER", "FASHIONOVA_USER").trimmed();
    if (username.isEmpty())
        username = QStringLiteral("FASHIONOVA_USER");
    QString password = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
    if (password.isEmpty()) {
        const QJsonObject identifiants = identifiantsOracleLocaux();
        if (identifiants.value("user").toString().compare(username, Qt::CaseInsensitive) == 0)
            password = identifiants.value("password").toString();
    }

    if (password.isEmpty()) {
        bool accepted = false;
        password = QInputDialog::getText(nullptr, QStringLiteral("Connexion Oracle"),
            QStringLiteral("Mot de passe de %1 :").arg(username), QLineEdit::Password,
            QString(), &accepted);
        if (!accepted)
            return 0;
    }

    QString erreurConnexion;
    if (username.isEmpty()
        || !Connection::createInstance().createConnect(username, password, &erreurConnexion)) {
        QMessageBox::critical(nullptr, QStringLiteral("Connexion à la base impossible"),
            QStringLiteral("Connexion au DSN « %1 » avec l'utilisateur « %2 » impossible.\n\n%3\n\n"
                           "Vérifie le DSN ODBC, le mot de passe et le service Oracle.")
                .arg(qEnvironmentVariable("FASHIONOVA_ODBC_DSN", "fashionnova"),
                     username, erreurConnexion));
        return 1;
    }

    QSet<QString> tablesDisponibles;
    QSqlQuery listeTables;
    if (!listeTables.exec(QStringLiteral("SELECT TABLE_NAME FROM USER_TABLES"))) {
        QMessageBox::critical(nullptr, QStringLiteral("Lecture du schéma impossible"),
                              listeTables.lastError().text());
        return 1;
    }
    while (listeTables.next())
        tablesDisponibles.insert(listeTables.value(0).toString().toUpper());

    const QStringList tablesRequises = {
        QStringLiteral("CLIENTS"), QStringLiteral("EMPLOYES"), QStringLiteral("COMMANDES"),
        QStringLiteral("CONTENIR"), QStringLiteral("MAQUETTES"), QStringLiteral("MACHINES"),
        QStringLiteral("ARTICLES")
    };
    QStringList tablesManquantes;
    for (const QString &table : tablesRequises)
        if (!tablesDisponibles.contains(table))
            tablesManquantes << table;
    if (!tablesManquantes.isEmpty()) {
        QString proprietaireAutre;
        if (tablesManquantes.contains(QStringLiteral("CLIENTS"))) {
            QSqlQuery proprietaire;
            proprietaire.prepare(QStringLiteral(
                "SELECT OWNER FROM ALL_TABLES WHERE TABLE_NAME = 'CLIENTS' AND ROWNUM = 1"));
            if (proprietaire.exec() && proprietaire.next())
                proprietaireAutre = proprietaire.value(0).toString();
        }
        const QString conseil = tablesDisponibles.isEmpty()
            ? QStringLiteral("Ce schéma est vide. Si c'est le schéma prévu pour le projet, "
                             "exécute fashionova_oracle_unifie.sql avec Run Script (F5) comme FASHIONOVA_USER.")
            : QStringLiteral("Ce schéma contient déjà des tables : ne relance pas le script unifié dessus. "
                             "Vérifie le propriétaire des tables et connecte l'application au schéma du projet.");
        const QString detailProprietaire = proprietaireAutre.isEmpty() ? QString()
            : QStringLiteral("\nCLIENTS est visible dans un autre schéma : %1.").arg(proprietaireAutre);
        QMessageBox::critical(nullptr, QStringLiteral("Schéma Fashionova incomplet"),
            QStringLiteral("Connexion Oracle : utilisateur %1. Tables manquantes : %2.%3\n\n%4")
                .arg(username, tablesManquantes.join(QStringLiteral(", ")),
                     detailProprietaire, conseil));
        return 1;
    }

    MainWindow w;
    w.showMaximized();
    return app.exec();
}
