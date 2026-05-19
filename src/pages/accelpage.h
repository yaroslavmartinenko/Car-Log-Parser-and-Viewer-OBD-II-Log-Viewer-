#pragma once
#include <QWidget>
#include <QElapsedTimer>
#include <cstdint>

class QLabel;
class QFrame;
class QPushButton;
class QTimer;
class QTableWidget;
class ArcGauge;

class AccelPage : public QWidget
{
    Q_OBJECT
public:
    explicit AccelPage(QWidget *parent = nullptr);

public slots:
    void onPidUpdated(uint8_t pid, double value);
    void onDisconnected();
    void onConnected();

    void onCsvComputeResult(double seconds);   // call from MainWindow CSV button

signals:
    void requestCsvCompute();

private slots:
    void start();
    void stop();
    void resetRun();
    void onTick();

private:
    QLabel       *m_timerLbl     = nullptr;
    QFrame       *m_progressFill = nullptr;
    QLabel       *m_status       = nullptr;
    QLabel       *m_mark60       = nullptr;
    QLabel       *m_mark100      = nullptr;
    QLabel       *m_mark160      = nullptr;
    QLabel       *m_csvResult    = nullptr;
    QPushButton  *m_startBtn     = nullptr;
    QPushButton  *m_stopBtn      = nullptr;
    QPushButton  *m_resetBtn     = nullptr;
    ArcGauge     *m_speedGauge   = nullptr;
    QTableWidget *m_history      = nullptr;
    QTimer       *m_timer        = nullptr;
    QElapsedTimer m_elapsed;
    bool          m_running      = false;
    double        m_lastSpeed    = 0.0;
};
