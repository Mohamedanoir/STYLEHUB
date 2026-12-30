#pragma once

#include <QObject>
#include <QSerialPort>
#include <QByteArray>
#include <QString>

class Arduino : public QObject
{
    Q_OBJECT

public:
    explicit Arduino(QObject *parent = nullptr);

    bool ouvrir(const QString &nomPort, QString *erreur = nullptr);
    void fermer();
    bool estConnecte() const;
    bool envoyerLigne(const QString &ligne);

signals:
    void ligneRecue(const QString &ligne);
    void erreurSerie(const QString &message);

private:
    void lireDonnees();

    QSerialPort m_port;
    QByteArray m_buffer;
    bool m_ignorerLigne = false;
};