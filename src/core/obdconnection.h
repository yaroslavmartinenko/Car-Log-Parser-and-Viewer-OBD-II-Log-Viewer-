#pragma once

#include <QObject>
#include <QTimer>
#include <QVector>
#include <cstdint>

#ifdef Q_OS_WIN
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

class ObdConnection : public QObject
{
    Q_OBJECT
public:
    enum class State { Disconnected, Initializing, Connected };

    explicit ObdConnection(QObject *parent = nullptr);
    ~ObdConnection() override;

    static QStringList availablePorts();

public slots:
    void setPort(const QString &portName);
    void setBaudRate(int baud = 38400);
    void setPollPids(const QVector<uint8_t> &pids);
    void setPollInterval(int ms = 200);

    bool connectToAdapter();
    void disconnectFromAdapter();

    State   state()       const { return m_state; }
    bool    isConnected() const { return m_state == State::Connected; }
    QString portName()    const { return m_portName; }

    // DTC scan/clear (call only when connected)
    void scanDtcs();
    void scanPendingDtcs();
    void clearDtcs();

signals:
    void connected();
    void disconnected();
    void pidValueUpdated(uint8_t pid, double value, qint64 timestampMs);
    void errorOccurred(const QString &message);

    // DTC scan results: list of "P0300" codes, flag=true if pending (Mode 07)
    void dtcCodesReceived(const QStringList &codes, bool pending);
    void dtcsCleared();

private slots:
    void onReadTimer();
    void onPollTimer();
    void onTimeout();

private:
    enum class PendingCmd { None, DtcScan, DtcPending, DtcClear };

    void sendRaw(const QByteArray &data);
    void processBuffer();
    void handleInitResponse(const QString &response);
    void handlePidResponse(const QString &response);
    void handleDtcScanResponse(const QString &rawResp, bool pending);
    void handleClearResponse(const QString &resp);
    void advanceInit();
    void setState(State s);

#ifdef Q_OS_WIN
    HANDLE  m_handle  = INVALID_HANDLE_VALUE;
#endif
    QTimer *m_read    = nullptr;
    QTimer *m_poll    = nullptr;
    QTimer *m_timeout = nullptr;

    State   m_state    = State::Disconnected;
    QString m_portName;
    int     m_baudRate = 38400;
    int     m_pollMs   = 200;

    QByteArray       m_buf;
    int              m_initStep   = 0;
    QVector<uint8_t> m_pids;
    int              m_pidIdx     = 0;
    uint8_t          m_pendingPid = 0;
    bool             m_waiting    = false;
    qint64           m_startMs    = 0;
    PendingCmd       m_pendingCmd = PendingCmd::None;
};
