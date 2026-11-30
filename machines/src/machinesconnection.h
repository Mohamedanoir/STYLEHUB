#pragma once
#include <QSqlDatabase>
#include <QString>
class MachinesConnection
{
public:
    static bool open(QString *error = nullptr);
    static bool isOpen();
    static QSqlDatabase database();
};
