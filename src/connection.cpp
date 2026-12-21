#include "connection.h"

#include <QInputDialog>
#include <QLineEdit>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>

bool Connection::open(QString *error)
{
    if (error) error->clear();
    QSettings settings;
    QString dsn = qEnvironmentVariable("FASHIONOVA_ORACLE_DSN").trimmed();
    if (dsn.isEmpty() && QSqlDatabase::contains()) {
        const QSqlDatabase shared = QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
        if (shared.isOpen()) dsn = shared.databaseName();
    }
    if (dsn.isEmpty()) {
        bool accepted = false;
        dsn = QInputDialog::getText(nullptr, QStringLiteral("Base commune FashioNova"),
            QStringLiteral("Nom de la source ODBC qui pointe vers la base commune du groupe :"),
            QLineEdit::Normal, settings.value(QStringLiteral("oracleCommun/dsn")).toString(), &accepted).trimmed();
        if (!accepted || dsn.isEmpty()) {
            if (error) *error = QStringLiteral("Connexion annulée : la source ODBC commune est obligatoire.");
            return false;
        }
    }
    const QString user = QStringLiteral("fashionova_user");
    // Réutiliser la connexion partagée quand le module est intégré à l'application commune.
    QSqlDatabase db = QSqlDatabase::contains()
        ? QSqlDatabase::database(QSqlDatabase::defaultConnection, false)
        : QSqlDatabase::addDatabase(QStringLiteral("QODBC"));
    if (!db.isOpen()) {
        if (db.driverName() != QStringLiteral("QODBC")) {
            if (error) *error = QStringLiteral("La connexion partagée doit utiliser Oracle via QODBC.");
            return false;
        }
        db.setDatabaseName(dsn);
        db.setUserName(user);
        // Conserver exactement le mot de passe ; ne pas supprimer les espaces.
        QString password = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
        if (password.isEmpty()) {
            bool accepted = false;
            password = QInputDialog::getText(nullptr, QStringLiteral("Connexion à la base commune"),
                QStringLiteral("Mot de passe Oracle pour %1 (source ODBC : %2) :").arg(user, dsn),
                QLineEdit::Password, QString(), &accepted);
            if (!accepted || password.isEmpty()) {
                if (error) *error = QStringLiteral("Connexion annulée : aucun mot de passe saisi.");
                return false;
            }
        }
        db.setPassword(password);
        if (!db.open()) {
            if (error) *error = QStringLiteral("%1\n\nSource ODBC : %2\nUtilisateur : %3")
                .arg(db.lastError().text(), dsn, user);
            return false;
        }
    }
    QSqlQuery identity(db);
    if (!identity.exec(QStringLiteral("SELECT USER FROM DUAL")) || !identity.next()) {
        if (error) *error = QStringLiteral("Impossible de vérifier le compte Oracle : %1")
            .arg(identity.lastError().text());
        return false;
    }
    if (identity.value(0).toString().compare(user, Qt::CaseInsensitive) != 0) {
        if (error) *error = QStringLiteral("La connexion utilise le compte %1. Sélectionnez la base commune avec le compte fashionova_user.")
            .arg(identity.value(0).toString());
        return false;
    }
    settings.setValue(QStringLiteral("oracleCommun/dsn"), db.databaseName());
    return true;
}

bool Connection::isOpen()
{
    const QSqlDatabase db = QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
    return db.isValid() && db.driverName() == QStringLiteral("QODBC") && db.isOpen();
}

QSqlDatabase Connection::database()
{
    return QSqlDatabase::database();
}
