#include "arduino.h"
#include <QDebug>
Arduino::Arduino(QObject *parent)
    : QObject(parent)
{
    connect(this, &QObject::destroyed, [](QObject *) {
        qWarning() << "DIAGNOSTIC : objet Arduino detruit";
    });
    connect(&m_port, &QSerialPort::readyRead,
            this, &Arduino::lireDonnees);

    connect(&m_port, &QSerialPort::errorOccurred,
            this, [this](QSerialPort::SerialPortError erreur) {
                if (erreur == QSerialPort::ResourceError) {
                    const QString message = m_port.errorString();
                    fermer();
                    emit erreurSerie(message);
                }
            });
}
bool Arduino::ouvrir(const QString &nomPort, QString *erreur)
{
    fermer();

    if (nomPort.trimmed().isEmpty()) {
        if (erreur)
            *erreur = QStringLiteral("Choisissez un port série.");
        return false;
    }

    m_port.setPortName(nomPort.trimmed());

    if (!m_port.open(QIODevice::ReadWrite)) {
        if (erreur)
            *erreur = m_port.errorString();
        return false;
    }

    const bool configurationOK =
        m_port.setBaudRate(QSerialPort::Baud9600)
        && m_port.setDataBits(QSerialPort::Data8)
        && m_port.setParity(QSerialPort::NoParity)
        && m_port.setStopBits(QSerialPort::OneStop)
        && m_port.setFlowControl(QSerialPort::NoFlowControl);

    if (!configurationOK) {
        if (erreur)
            *erreur = m_port.errorString();
        fermer();
        return false;
    }
    // Activer DTR pour permettre le redémarrage de l'UNO.
    if (!m_port.setDataTerminalReady(true)) {
        qWarning() << "DTR :" << m_port.errorString();
    }
    return true;
}

void Arduino::fermer()
{
    if (m_port.isOpen())
        m_port.close();

    m_buffer.clear();
    m_ignorerLigne = false;
}

bool Arduino::estConnecte() const
{
    return m_port.isOpen();
}

bool Arduino::envoyerLigne(const QString &ligne)
{
    if (!estConnecte()
        || ligne.contains('\n')
        || ligne.contains('\r')) {
        return false;
    }

    const QByteArray donnees = ligne.toUtf8() + '\n';

    if (donnees.size() > 128)
        return false;

    return m_port.write(donnees) == donnees.size();
}

void Arduino::lireDonnees()
{
    const QByteArray donnees = m_port.readAll();
    qInfo() << "RX brut Arduino :" << donnees;
    for (char caractere : donnees) {
        if (caractere == '\r')
            continue;

        if (caractere == '\n') {
            if (!m_ignorerLigne && !m_buffer.isEmpty()) {
                const QString ligne =
                    QString::fromUtf8(m_buffer).trimmed();

                // Réinitialiser avant d'émettre le signal.
                m_buffer.clear();

                if (!ligne.isEmpty())
                    emit ligneRecue(ligne);
            }

            m_buffer.clear();
            m_ignorerLigne = false;
            continue;
        }

        if (m_ignorerLigne)
            continue;

        if (m_buffer.size() >= 128) {
            m_buffer.clear();
            m_ignorerLigne = true;
        } else {
            m_buffer.append(caractere);
        }
    }
}