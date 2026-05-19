#pragma once
#include <QWidget>
#include <cstdint>

class QLabel;

class HomeScreen : public QWidget
{
    Q_OBJECT
public:
    explicit HomeScreen(QWidget *parent = nullptr);

public slots:
    void onPidUpdated(uint8_t pid, double value);
    void onConnected(const QString &portName);
    void onDisconnected();
    void onDtcCountChanged(int total, int crit);

signals:
    void tileClicked(int pageIndex);

private:
    QLabel *m_qsAdapter     = nullptr;
    QLabel *m_qsAdapterMeta = nullptr;
    QLabel *m_qsRpm         = nullptr;
    QLabel *m_qsSpeed       = nullptr;
    QLabel *m_qsDtc         = nullptr;
    QLabel *m_qsDtcMeta     = nullptr;
};
