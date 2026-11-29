#include "connection.h"
#include <QSqlError>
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
    db.setDatabaseName("Source_Projet2A");
    db.setUserName(username.trimmed());
    db.setPassword(password);

    if (db.open()) {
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
}
