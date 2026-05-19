#include "obdconnection.h"
#include "obdpids.h"

#include <QDateTime>
#include <QRegularExpression>

#ifdef Q_OS_WIN
#  include <winreg.h>
#endif

static const QByteArray kInitCmds[] = {
    "ATZ\r",
    "ATE0\r",
    "ATL0\r",
    "ATH0\r",
    "ATSP0\r",
};
static constexpr int kInitSteps = static_cast<int>(sizeof(kInitCmds) / sizeof(kInitCmds[0]));

ObdConnection::ObdConnection(QObject *parent) : QObject(parent)
{
    m_read    = new QTimer(this);
    m_poll    = new QTimer(this);
    m_timeout = new QTimer(this);
    m_read->setInterval(20);
    m_poll->setSingleShot(false);
    m_timeout->setSingleShot(true);

    connect(m_read,    &QTimer::timeout, this, &ObdConnection::onReadTimer);
    connect(m_poll,    &QTimer::timeout, this, &ObdConnection::onPollTimer);
    connect(m_timeout, &QTimer::timeout, this, &ObdConnection::onTimeout);

    m_pids = {0x0C, 0x0D, 0x05, 0x04, 0x0F, 0x11, 0x2F,
              0x0B, 0x10, 0x5E, 0x33};
}

ObdConnection::~ObdConnection()
{
    disconnectFromAdapter();
}

QStringList ObdConnection::availablePorts()
{
    QStringList list;
#ifdef Q_OS_WIN
    HKEY key;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                      "HARDWARE\\DEVICEMAP\\SERIALCOMM",
                      0, KEY_READ, &key) == ERROR_SUCCESS)
    {
        DWORD idx = 0;
        char  valueName[256];
        BYTE  data[256];
        DWORD nameLen, dataLen, type;
        while (true) {
            nameLen = sizeof(valueName);
            dataLen = sizeof(data);
            LONG res = RegEnumValueA(key, idx++, valueName, &nameLen,
                                     nullptr, &type, data, &dataLen);
            if (res != ERROR_SUCCESS) break;
            if (type == REG_SZ)
                list << QString::fromLatin1(reinterpret_cast<char *>(data));
        }
        RegCloseKey(key);
    }

    // Fallback: enumerate device names that start with COM
    {
        constexpr DWORD bufferSize = 65536;
        char buffer[bufferSize] = {};
        DWORD result = QueryDosDeviceA(nullptr, buffer, bufferSize);
        if (result != 0) {
            const char *p = buffer;
            while (*p) {
                QString name = QString::fromLatin1(p);
                if (name.startsWith("COM", Qt::CaseInsensitive))
                    list << name;
                p += strlen(p) + 1;
            }
        }
    }

    list.removeDuplicates();
    list.sort();
#endif
    return list;
}

void ObdConnection::setPort(const QString &p)                 { m_portName = p; }
void ObdConnection::setBaudRate(int b)                        { m_baudRate = b; }
void ObdConnection::setPollPids(const QVector<uint8_t> &pids) { m_pids = pids; }
void ObdConnection::setPollInterval(int ms)                   { m_pollMs = ms; }

bool ObdConnection::connectToAdapter()
{
    if (m_portName.isEmpty()) {
        emit errorOccurred(tr("Порт не вибрано"));
        return false;
    }

    if (!availablePorts().contains(m_portName)) {
        emit errorOccurred(tr("Порт %1 не знайдено або неактивний").arg(m_portName));
        return false;
    }

#ifdef Q_OS_WIN
    QString portPath = QStringLiteral("\\\\.\\") + m_portName;
    m_handle = CreateFileA(portPath.toLatin1().constData(),
                           GENERIC_READ | GENERIC_WRITE,
                           0, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (m_handle == INVALID_HANDLE_VALUE) {
        emit errorOccurred(tr("Не вдалось відкрити %1 (код %2)")
                               .arg(m_portName)
                               .arg(static_cast<int>(GetLastError())));
        return false;
    }

    DCB dcb = {};
    dcb.DCBlength      = sizeof(DCB);
    GetCommState(m_handle, &dcb);
    dcb.BaudRate       = static_cast<DWORD>(m_baudRate);
    dcb.ByteSize       = 8;
    dcb.StopBits       = ONESTOPBIT;
    dcb.Parity         = NOPARITY;
    dcb.fBinary        = TRUE;
    dcb.fParity        = FALSE;
    dcb.fOutxCtsFlow   = FALSE;
    dcb.fOutxDsrFlow   = FALSE;
    dcb.fDtrControl    = DTR_CONTROL_ENABLE;
    dcb.fRtsControl    = RTS_CONTROL_ENABLE;
    dcb.fOutX          = FALSE;
    dcb.fInX           = FALSE;
    SetCommState(m_handle, &dcb);

    COMMTIMEOUTS ct = {};
    ct.ReadIntervalTimeout         = MAXDWORD;
    ct.ReadTotalTimeoutMultiplier  = 0;
    ct.ReadTotalTimeoutConstant    = 0;
    ct.WriteTotalTimeoutMultiplier = 0;
    ct.WriteTotalTimeoutConstant   = 0;
    SetCommTimeouts(m_handle, &ct);
#else
    emit errorOccurred(tr("Ця платформа не підтримується"));
    return false;
#endif

    m_buf.clear();
    m_initStep = 0;
    m_waiting  = false;
    m_startMs  = QDateTime::currentMSecsSinceEpoch();
    setState(State::Initializing);
    m_read->start();
    advanceInit();
    return true;
}

void ObdConnection::disconnectFromAdapter()
{
    m_read->stop();
    m_poll->stop();
    m_timeout->stop();
    m_waiting = false;
#ifdef Q_OS_WIN
    if (m_handle != INVALID_HANDLE_VALUE) {
        CloseHandle(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
    }
#endif
    setState(State::Disconnected);
}

void ObdConnection::sendRaw(const QByteArray &data)
{
#ifdef Q_OS_WIN
    if (m_handle == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(m_handle, data.constData(),
              static_cast<DWORD>(data.size()), &written, nullptr);
#endif
    m_timeout->start(3000);
}

void ObdConnection::onReadTimer()
{
#ifdef Q_OS_WIN
    if (m_handle == INVALID_HANDLE_VALUE) return;
    char  buf[256];
    DWORD bytesRead = 0;
    if (ReadFile(m_handle, buf, sizeof(buf), &bytesRead, nullptr) && bytesRead > 0) {
        m_buf.append(buf, static_cast<int>(bytesRead));
        processBuffer();
    }
#endif
}

void ObdConnection::processBuffer()
{
    int idx = m_buf.indexOf('>');
    if (idx < 0) return;

    QString rawResp = QString::fromLatin1(m_buf.left(idx));
    QString resp    = rawResp.simplified();
    m_buf.remove(0, idx + 1);
    m_timeout->stop();

    if (m_state == State::Initializing) {
        handleInitResponse(resp);
    } else if (m_state == State::Connected && m_waiting) {
        switch (m_pendingCmd) {
        case PendingCmd::None:
            handlePidResponse(resp);
            break;
        case PendingCmd::DtcScan:
        case PendingCmd::DtcPending:
            handleDtcScanResponse(rawResp, m_pendingCmd == PendingCmd::DtcPending);
            break;
        case PendingCmd::DtcClear:
            handleClearResponse(resp);
            break;
        }
    }

    if (m_buf.contains('>'))
        processBuffer();
}

void ObdConnection::scanDtcs()
{
    if (!isConnected()) return;
    m_poll->stop();
    m_pendingCmd = PendingCmd::DtcScan;
    m_waiting    = true;
    sendRaw("03\r");
}

void ObdConnection::scanPendingDtcs()
{
    if (!isConnected()) return;
    m_poll->stop();
    m_pendingCmd = PendingCmd::DtcPending;
    m_waiting    = true;
    sendRaw("07\r");
}

void ObdConnection::clearDtcs()
{
    if (!isConnected()) return;
    m_poll->stop();
    m_pendingCmd = PendingCmd::DtcClear;
    m_waiting    = true;
    sendRaw("04\r");
}

void ObdConnection::handleDtcScanResponse(const QString &rawResp, bool pending)
{
    m_waiting    = false;
    m_pendingCmd = PendingCmd::None;
    if (!m_poll->isActive()) m_poll->start(m_pollMs);

    QStringList codes;
    const bool noData = rawResp.contains("NO DATA",  Qt::CaseInsensitive)
                     || rawResp.contains("UNABLE",   Qt::CaseInsensitive)
                     || rawResp.contains("CAN ERROR", Qt::CaseInsensitive);
    if (!noData) {
        const QString modeCode = pending ? "47" : "43";
        QByteArray allBytes;
        const QStringList lines = rawResp.split(
            QRegularExpression("[\\r\\n]+"), Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            QString clean = line.simplified().replace(" ", "").toUpper();
            if (!clean.startsWith(modeCode)) continue;
            clean = clean.mid(2);
            for (int i = 0; i + 3 < clean.length(); i += 4) {
                bool ok1, ok2;
                int hi = clean.mid(i, 2).toInt(&ok1, 16);
                int lo = clean.mid(i + 2, 2).toInt(&ok2, 16);
                if (ok1 && ok2) {
                    allBytes.append(static_cast<char>(hi));
                    allBytes.append(static_cast<char>(lo));
                }
            }
        }
        for (int i = 0; i + 1 < allBytes.size(); i += 2) {
            auto hi = static_cast<uint8_t>(allBytes[i]);
            auto lo = static_cast<uint8_t>(allBytes[i + 1]);
            if (hi == 0 && lo == 0) continue;
            const char systems[] = "PCBU";
            char sys = systems[(hi >> 6) & 0x03];
            int d1 = (hi >> 4) & 0x03;
            int d2 = hi & 0x0F;
            QString code = QString(1, QChar(sys))
                + QString::number(d1)
                + QString::number(d2, 16).toUpper()
                + QString::number(lo, 16).rightJustified(2, '0').toUpper();
            if (!codes.contains(code))
                codes << code;
        }
    }
    emit dtcCodesReceived(codes, pending);
}

void ObdConnection::handleClearResponse(const QString &resp)
{
    m_waiting    = false;
    m_pendingCmd = PendingCmd::None;
    if (!m_poll->isActive()) m_poll->start(m_pollMs);
    if (!resp.contains("ERROR") && !resp.contains("UNABLE")) {
        emit dtcsCleared();
    } else {
        emit errorOccurred(tr("Не вдалося очистити DTC: %1").arg(resp));
    }
}

void ObdConnection::advanceInit()
{
    if (m_initStep < kInitSteps) {
        sendRaw(kInitCmds[m_initStep]);
    } else {
        m_waiting = false;
        m_pidIdx = 0;
        m_startMs = QDateTime::currentMSecsSinceEpoch();
        setState(State::Connected);
        m_poll->start(m_pollMs);
        emit connected();
    }
}

void ObdConnection::handleInitResponse(const QString &resp)
{
    if (resp.contains("UNABLE") || resp.contains("ERR")) {
        emit errorOccurred(tr("Ініціалізація ELM327 не вдалась: %1").arg(resp));
        disconnectFromAdapter();
        return;
    }
    m_initStep++;
    advanceInit();
}

void ObdConnection::onPollTimer()
{
    if (m_pids.isEmpty() || m_waiting) return;
    m_pendingPid = m_pids[m_pidIdx % m_pids.size()];
    m_pidIdx++;
    m_waiting = true;
    QByteArray cmd;
    cmd += QString::number(0x01, 16).rightJustified(2, '0').toUpper().toLatin1();
    cmd += QString::number(m_pendingPid, 16).rightJustified(2, '0').toUpper().toLatin1();
    cmd += '\r';
    sendRaw(cmd);
}

void ObdConnection::handlePidResponse(const QString &resp)
{
    m_waiting = false;
    if (resp.isEmpty() || resp.contains("NO DATA") || resp.contains("ERROR") ||
        resp.contains("?") || resp.contains("UNABLE") || resp.contains("SEARCHING"))
        return;
    QString clean = resp.simplified().replace(" ", "").toUpper();
    QString prefix = "41" + QString::number(m_pendingPid, 16).rightJustified(2, '0').toUpper();
    if (!clean.startsWith(prefix)) return;
    QByteArray dataBytes;
    for (int i = 4; i + 1 < clean.length(); i += 2) {
        bool ok;
        int b = clean.mid(i, 2).toInt(&ok, 16);
        if (ok) dataBytes.append(static_cast<char>(b));
    }
    if (dataBytes.isEmpty()) return;
    double val = parsePidValue(m_pendingPid, dataBytes);
    qint64 ts = QDateTime::currentMSecsSinceEpoch() - m_startMs;
    emit pidValueUpdated(m_pendingPid, val, ts);
}

void ObdConnection::onTimeout()
{
    m_waiting = false;
    if (m_state == State::Initializing) {
        emit errorOccurred(tr("Таймаут ініціалізації ELM327. Перевірте підключення та порт."));
        disconnectFromAdapter();
    }
}

void ObdConnection::setState(State s)
{
    if (m_state == s) return;
    m_state = s;
    if (s == State::Disconnected)
        emit disconnected();
}
