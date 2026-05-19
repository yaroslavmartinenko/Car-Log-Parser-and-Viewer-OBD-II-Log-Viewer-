#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QMap>
#include <cstdint>

// ECU chip diagram with neon pins (lights up the pin matching active PID)
class ChipDiagram : public QWidget
{
    Q_OBJECT
public:
    explicit ChipDiagram(QWidget *parent = nullptr);
    void setActivePid(uint8_t pid, const QString &name);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    uint8_t  m_pid = 0xFF;
    QString  m_name;
};

class SensorPage : public QWidget
{
    Q_OBJECT
public:
    explicit SensorPage(QWidget *parent = nullptr);

public slots:
    void onPidUpdated(uint8_t pid, double value);
    void onDisconnected();

private slots:
    void onRowSelected();

private:
    QTableWidget        *m_table = nullptr;
    QMap<uint8_t, int>   m_pidRow;
    QMap<int, uint8_t>   m_rowPid;
    QMap<int, QString>   m_rowName;
    QLabel              *m_statusLbl   = nullptr;
    ChipDiagram         *m_chip        = nullptr;
    QLabel              *m_activePidL  = nullptr;
    QLabel              *m_activeNameL = nullptr;
    QLabel              *m_activeValL  = nullptr;
};
