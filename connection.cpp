#include "connection.h"
#include "maquettes/maquette.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>

Connection& Connection::createInstance()
{
    static Connection instance;
    return instance;
}

bool Connection::createConnect(const QString &username, const QString &password,
                               QString *errorMessage)
{
    if (errorMessage) errorMessage->clear();
    // Les QSqlQuery du modèle utilisent la connexion Qt par défaut.
    // Il faut donc ouvrir le pilote sur cette même connexion.
    const QString connectionName = QSqlDatabase::defaultConnection;
    if (QSqlDatabase::contains(connectionName))
        db = QSqlDatabase::database(connectionName);
    else
        db = QSqlDatabase::addDatabase("QODBC");

    if (db.isOpen()) return true;
    db.setDatabaseName(qEnvironmentVariable("FASHIONOVA_ODBC_DSN", "fashionnova"));
    db.setUserName(username.trimmed());
    db.setPassword(password);

    if (db.open()) {
        QSet<QString> colonnesMaquettes;
        QSqlQuery colonnes(db);
        colonnes.setForwardOnly(true);
        if (colonnes.exec("SELECT COLUMN_NAME FROM USER_TAB_COLUMNS WHERE TABLE_NAME = 'MAQUETTES'")) {
            while (colonnes.next())
                colonnesMaquettes.insert(colonnes.value(0).toString());
        } else {
            qWarning() << "Lecture des colonnes de MAQUETTES :" << colonnes.lastError().text();
        }
        Maquette::setColonnesMesures(colonnesMaquettes);
        Maquette::setColonneVues(colonnesMaquettes.contains(QStringLiteral("NB_VUES")));
        qDebug() << "Connexion reussie";
        return true;
    }
    const QString detail = db.lastError().text();
    if (errorMessage) *errorMessage = detail;
    qDebug() << "Echec :" << detail;
    return false;
}

void Connection::closeConnect()
{
    db.close();
    Maquette::setColonnesMesures({});
    Maquette::setColonneVues(false);
}

