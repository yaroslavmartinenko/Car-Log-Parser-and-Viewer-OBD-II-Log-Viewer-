#pragma once
#include <QWidget>
#include <QLabel>
#include <cstdint>

class StatTile : public QWidget
{
    Q_OBJECT
public:
    StatTile(const QString &title, const QString &unit,
             const QString &accent, QWidget *parent = nullptr);
    void setValue(const QString &text);
    void setInactive();
private:
    QLabel *m_valueLbl = nullptr;
    QString m_accent;
};

// ──────────────────────────────────────────────────
class FuelStatsPage : public QWidget
{
    Q_OBJECT
public:
    explicit FuelStatsPage(QWidget *parent = nullptr);

public slots:
    void onPidUpdated(uint8_t pid, double value);
    void onConnected();
    void onDisconnected();

private slots:
    void resetTrip();

private:
    void accumulate(qint64 nowMs);
    void refreshInstant();
    void refreshTrip();
    void refreshLifetime();
    void loadLifetime();
    void saveLifetime();

    // Live PID values
    double m_speedKmh   = 0.0;
    double m_fuelRateLh = 0.0;   // from PID 0x5E or MAF fallback
    double m_mafGs      = 0.0;   // fallback for fuel rate calc
    double m_mapKpa     = 0.0;
    double m_baroKpa    = 101.3;
    bool   m_hasFuelPid = false;  // true once 0x5E received
    qint64 m_lastAccMs  = 0;
    bool   m_active     = false;

    // Trip accumulators
    double m_tripFuelL  = 0.0;
    double m_tripDistKm = 0.0;
    double m_tripTimeH  = 0.0;

    // Lifetime (persisted)
    double m_lifeFuelL  = 0.0;
    double m_lifeDistKm = 0.0;
    double m_lifeTimeH  = 0.0;

    // UI
    StatTile *m_tInstLh    = nullptr;
    StatTile *m_tInstL100  = nullptr;
    StatTile *m_tInstSpeed = nullptr;
    StatTile *m_tInstBoost = nullptr;

    StatTile *m_tTripFuel  = nullptr;
    StatTile *m_tTripDist  = nullptr;
    StatTile *m_tTripTime  = nullptr;
    StatTile *m_tTripAvg   = nullptr;

    StatTile *m_tLifeFuel  = nullptr;
    StatTile *m_tLifeDist  = nullptr;
    StatTile *m_tLifeTime  = nullptr;
    StatTile *m_tLifeAvg   = nullptr;

    QLabel   *m_statusLbl  = nullptr;
};
