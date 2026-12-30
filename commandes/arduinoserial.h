#ifndef ARDUINOSERIAL_H
#define ARDUINOSERIAL_H

#include <QMutex>
#include <QStringList>
#include <QThread>

class ArduinoSerialWorker : public QThread
{
    Q_OBJECT
public:
    explicit ArduinoSerialWorker(QObject *parent = nullptr);
    ~ArduinoSerialWorker() override;

    void startPort(const QString &portName);
    void stopPort();
    void sendLine(const QString &line);

signals:
    void lineReceived(const QString &line);
    void connectionChanged(bool connected, const QString &message);

protected:
    void run() override;

private:
    QString m_portName;
    QMutex m_mutex;
    QStringList m_pendingLines;
};

#endif // ARDUINOSERIAL_H
