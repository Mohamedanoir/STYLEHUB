#include "arduinoserial.h"

#include <QMutexLocker>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

ArduinoSerialWorker::ArduinoSerialWorker(QObject *parent) : QThread(parent) {}

ArduinoSerialWorker::~ArduinoSerialWorker()
{
    stopPort();
}

void ArduinoSerialWorker::startPort(const QString &portName)
{
    stopPort();
    m_portName = portName.trimmed();
    if (!m_portName.isEmpty())
        start();
}

void ArduinoSerialWorker::stopPort()
{
    if (isRunning()) {
        requestInterruption();
        wait();
    }
    QMutexLocker lock(&m_mutex);
    m_pendingLines.clear();
}

void ArduinoSerialWorker::sendLine(const QString &line)
{
    QMutexLocker lock(&m_mutex);
    m_pendingLines.append(line + QLatin1Char('\n'));
}

void ArduinoSerialWorker::run()
{
#ifdef Q_OS_WIN
    QString deviceName = m_portName;
    if (!deviceName.startsWith(QStringLiteral("\\\\.\\")))
        deviceName.prepend(QStringLiteral("\\\\.\\"));

    HANDLE port = CreateFileW(reinterpret_cast<LPCWSTR>(deviceName.utf16()),
                              GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (port == INVALID_HANDLE_VALUE) {
        emit connectionChanged(false, tr("Impossible d’ouvrir %1 (code %2)")
                                   .arg(m_portName).arg(GetLastError()));
        return;
    }

    DCB settings{};
    settings.DCBlength = sizeof(settings);
    if (!GetCommState(port, &settings)) {
        const DWORD error = GetLastError();
        CloseHandle(port);
        emit connectionChanged(false, tr("Configuration de %1 impossible (code %2)")
                                   .arg(m_portName).arg(error));
        return;
    }
    settings.BaudRate = CBR_9600;
    settings.ByteSize = 8;
    settings.Parity = NOPARITY;
    settings.StopBits = ONESTOPBIT;
    if (!SetCommState(port, &settings)) {
        const DWORD error = GetLastError();
        CloseHandle(port);
        emit connectionChanged(false, tr("Configuration de %1 impossible (code %2)")
                                   .arg(m_portName).arg(error));
        return;
    }

    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    SetCommTimeouts(port, &timeouts);
    PurgeComm(port, PURGE_RXCLEAR | PURGE_TXCLEAR);
    emit connectionChanged(true, tr("Arduino connecté sur %1").arg(m_portName));

    QByteArray pendingInput;
    while (!isInterruptionRequested()) {
        QStringList outgoing;
        {
            QMutexLocker lock(&m_mutex);
            outgoing.swap(m_pendingLines);
        }
        for (const QString &line : outgoing) {
            const QByteArray bytes = line.toUtf8();
            DWORD written = 0;
            if (!WriteFile(port, bytes.constData(), static_cast<DWORD>(bytes.size()), &written, nullptr)
                || written != static_cast<DWORD>(bytes.size())) {
                emit connectionChanged(false, tr("Écriture impossible sur %1").arg(m_portName));
                CloseHandle(port);
                return;
            }
        }

        char buffer[128];
        DWORD received = 0;
        if (!ReadFile(port, buffer, sizeof(buffer), &received, nullptr)) {
            emit connectionChanged(false, tr("Lecture impossible sur %1").arg(m_portName));
            CloseHandle(port);
            return;
        }
        if (received == 0)
            continue;

        pendingInput.append(buffer, static_cast<qsizetype>(received));
        qsizetype newline = -1;
        while ((newline = pendingInput.indexOf('\n')) >= 0) {
            const QString line = QString::fromUtf8(pendingInput.left(newline)).trimmed();
            pendingInput.remove(0, newline + 1);
            if (!line.isEmpty())
                emit lineReceived(line);
        }
    }

    CloseHandle(port);
    emit connectionChanged(false, tr("Arduino déconnecté"));
#else
    emit connectionChanged(false, tr("La liaison Arduino est disponible uniquement sous Windows."));
#endif
}
