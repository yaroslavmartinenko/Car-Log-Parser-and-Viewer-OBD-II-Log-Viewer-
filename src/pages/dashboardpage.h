#pragma once
#include <QWidget>
#include <QLabel>
#include <QMap>
#include <QVector>
#include <QColor>
#include <cstdint>

struct ArcZone { double from, to; QColor color; };

// ─────────────────────────────────────────────────────
// ArcGauge  — circular instrument with zone arcs + glow
// ─────────────────────────────────────────────────────
class ArcGauge : public QWidget
{
    Q_OBJECT
public:
    ArcGauge(const QString &label, const QString &unit,
             double minVal, double maxVal,
             const QVector<ArcZone> &zones = {},
             double redline = -1.0,
             QWidget *parent = nullptr);

    void setValue(double val);
    void setInactive();
    QSize sizeHint()        const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QString          m_label, m_unit;
    double           m_min, m_max, m_val = 0.0, m_redline;
    bool             m_active = false;
    QVector<ArcZone> m_zones;
};

// ─────────────────────────────────────────────────────
// Sparkline  — tiny line+area chart
// ─────────────────────────────────────────────────────
class Sparkline : public QWidget
{
    Q_OBJECT
public:
    explicit Sparkline(QColor color, QWidget *parent = nullptr);
    void pushValue(double v);
    void clear();
    QSize minimumSizeHint() const override { return {60, 28}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QColor          m_color;
    QVector<double> m_data;
    static constexpr int MAX_POINTS = 60;
};

// ─────────────────────────────────────────────────────
// MiniCard  — compact metric tile with progress bar + sparkline
// ─────────────────────────────────────────────────────
class MiniCard : public QWidget
{
    Q_OBJECT
public:
    MiniCard(const QString &title, const QString &unit,
             double minVal, double maxVal,
             QColor accent,
             QWidget *parent = nullptr);
    void setValue(double val);
    void setInactive();

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QString    m_title, m_unit;
    double     m_min, m_max, m_val = 0.0;
    QColor     m_accent;
    bool       m_active = false;
    QLabel    *m_titleLbl = nullptr;
    QLabel    *m_valueLbl = nullptr;
    Sparkline *m_spark    = nullptr;
};

// ─────────────────────────────────────────────────────
// StatusReadout  — small label for the bottom status strip
// ─────────────────────────────────────────────────────
class StatusReadout : public QWidget
{
    Q_OBJECT
public:
    StatusReadout(const QString &label, QWidget *parent = nullptr);
    void setValue(const QString &text);
    void setInactive();
private:
    QLabel *m_value = nullptr;
};

// ─────────────────────────────────────────────────────
// DashboardPage
// ─────────────────────────────────────────────────────
class DashboardPage : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardPage(QWidget *parent = nullptr);

public slots:
    void onPidUpdated(uint8_t pid, double value);
    void onDisconnected();

private:
    ArcGauge                *m_rpmGauge   = nullptr;
    ArcGauge                *m_speedGauge = nullptr;
    ArcGauge                *m_coolGauge  = nullptr;
    QMap<uint8_t, MiniCard*> m_cards;
    QLabel                  *m_statusLbl  = nullptr;

    // Status strip
    StatusReadout *m_srMaf      = nullptr;
    StatusReadout *m_srVoltage  = nullptr;
    StatusReadout *m_srFuelRate = nullptr;
    StatusReadout *m_srFuelTrim = nullptr;
    StatusReadout *m_srIntake   = nullptr;
    StatusReadout *m_srEngLoad  = nullptr;
};
