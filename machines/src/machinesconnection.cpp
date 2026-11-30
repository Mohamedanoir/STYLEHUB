#include "machinesconnection.h"
bool MachinesConnection::open(QString *error)
{
    if (error) error->clear();
    if (isOpen()) return true;
    if (error) *error = QStringLiteral("La connexion Oracle commune doit être ouverte avant la page Machines.");
    return false;
}
bool MachinesConnection::isOpen()
{
    const QSqlDatabase db = QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
    return db.isValid() && db.isOpen() && db.driverName() == QStringLiteral("QODBC");
}
QSqlDatabase MachinesConnection::database()
{
    return QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
}
