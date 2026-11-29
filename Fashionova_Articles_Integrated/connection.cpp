#include "connection.h"
#include <QSqlError>
#include <QInputDialog>
#include <QLineEdit>

Connection::Connection() {}

bool Connection::createconnect()
{
    db = QSqlDatabase::addDatabase("QODBC");
    db.setDatabaseName(qEnvironmentVariable("FASHIONOVA_ODBC_DSN", "Source_Projet2"));
    db.setUserName(qEnvironmentVariable("FASHIONOVA_DB_USER", "FASHIONOVA_USER"));

    QString password = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
    if (password.isEmpty()) {
        bool accepted = false;
        password = QInputDialog::getText(nullptr, "Connexion Oracle",
                                         "Mot de passe de FASHIONOVA_USER :",
                                         QLineEdit::Password, QString(), &accepted);
        if (!accepted) return false;
    }
    db.setPassword(password);

    if (db.open())
        return true;
    return false;
}

void Connection::closeConnect() { db.close(); }
QString Connection::lastError() const { return db.lastError().text(); }
