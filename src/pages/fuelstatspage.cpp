#include "fuelstatspage.h"
#include "barchart.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QFont>
#include <QSettings>
#include <QDateTime>

// ══════════════════════════════════════════════════
// StatTile
// ══════════════════════════════════════════════════
StatTile::StatTile(const QString &title, const QString &unit,
                   const QString &accent, QWidget *parent)
    : QWidget(parent), m_accent(accent)
{
    setMinimumSize(160, 100);
    setStyleSheet(
        "StatTile {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.08); border-radius:12px; }");

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(12, 10, 12, 10);
    lay->setSpacing(2);
    lay->setAlignment(Qt::AlignCenter);

    auto *titleLbl = new QLabel(title, this);
    titleLbl->setAlignment(Qt::AlignCenter);
    titleLbl->setStyleSheet(
        QString("color:%1; font-size:8pt; font-weight:bold; background:transparent;")
            .arg(accent));
    titleLbl->setWordWrap(true);

    m_valueLbl = new QLabel("—", this);
    m_valueLbl->setAlignment(Qt::AlignCenter);
    QFont vf("Segoe UI", 22, QFont::Bold);
    m_valueLbl->setFont(vf);
    m_valueLbl->setStyleSheet("color:#2a3850; background:transparent;");

    auto *unitLbl = new QLabel(unit, this);
    unitLbl->setAlignment(Qt::AlignCenter);
    unitLbl->setStyleSheet("color:#5d7a90; font-size:8pt; background:transparent;");

    lay->addWidget(titleLbl);
    lay->addWidget(m_valueLbl);
    lay->addWidget(unitLbl);
}

void StatTile::setValue(const QString &text)
{
    m_valueLbl->setText(text);
    m_valueLbl->setStyleSheet(
        QString("color:%1; background:transparent;").arg(m_accent));
}

void StatTile::setInactive()
{
    m_valueLbl->setText("—");
    m_valueLbl->setStyleSheet("color:#2a3850; background:transparent;");
}

// ══════════════════════════════════════════════════
// FuelStatsPage
// ══════════════════════════════════════════════════
static QFrame *sectionLabel(const QString &text, QWidget *parent)
{
    auto *f = new QFrame(parent);
    auto *lay = new QHBoxLayout(f);
    lay->setContentsMargins(0, 4, 0, 0);
    auto *lbl = new QLabel(text, f);
    lbl->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:7pt; font-weight:600; background:transparent; letter-spacing:3px;");
    auto *line = new QFrame(f);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("color:rgba(216,224,231,0.08); background:rgba(216,224,231,0.08); max-height:1px;");
    lay->addWidget(lbl);
    lay->addWidget(line, 1);
    return f;
}

FuelStatsPage::FuelStatsPage(QWidget *parent) : QWidget(parent)
{
    loadLifetime();

    auto *scroll = new QWidget(this);
    auto *root   = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(scroll);

    auto *lay = new QVBoxLayout(scroll);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(6);

    // ── Bar chart at top (overview) ──
    auto *chartFrame = new QFrame(scroll);
    chartFrame->setObjectName("fuelChartCard");
    chartFrame->setStyleSheet(
        "QFrame#fuelChartCard {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.07);"
        " border-radius: 14px; }");
    auto *cfLay = new QVBoxLayout(chartFrame);
    cfLay->setContentsMargins(18, 16, 18, 16);
    cfLay->setSpacing(10);

    auto *cfHead = new QHBoxLayout();
    auto *cfTitle = new QLabel(tr("Витрата за місяцями"), chartFrame);
    cfTitle->setStyleSheet("color:#d8e0e7; font-size:12pt; font-weight:600; background:transparent;");
    auto *cfSub = new QLabel(tr("Л / МІСЯЦЬ"), chartFrame);
    cfSub->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:8pt; letter-spacing:2px; background:transparent;");
    cfHead->addWidget(cfTitle);
    cfHead->addStretch();
    cfHead->addWidget(cfSub);
    cfLay->addLayout(cfHead);

    auto *bar = new BarChart(QColor(0x6c, 0xb6, 0xff), chartFrame);
    bar->setMinimumHeight(160);
    bar->setData({38, 42, 35, 48, 52, 44, 39, 41, 47, 50, 36, 45},
                 {tr("Січ"), tr("Лют"), tr("Бер"), tr("Кві"), tr("Тра"), tr("Чер"),
                  tr("Лип"), tr("Сер"), tr("Вер"), tr("Жов"), tr("Лис"), tr("Гру")});
    cfLay->addWidget(bar);

    lay->addWidget(chartFrame);

    m_statusLbl = new QLabel(
        tr("OBD не підключено — підключіться через бічну панель"), scroll);
    m_statusLbl->setAlignment(Qt::AlignCenter);
    m_statusLbl->setStyleSheet(
        "color:#4d6070; font-size:10pt; background:transparent;"
        "padding:8px; border:1px dashed #2a3d55; border-radius:6px;");

    // ── Миттєво ──
    lay->addWidget(sectionLabel(tr("МИТТЄВО"), scroll));
    auto *g0 = new QGridLayout(); g0->setSpacing(10);
    m_tInstLh    = new StatTile(tr("Розхід\nпалива"),  "л/год",     "#4fc3f7", scroll);
    m_tInstL100  = new StatTile(tr("Розхід\n(поточний)"), "л/100км","#89b4fa", scroll);
    m_tInstSpeed = new StatTile(tr("Швидкість"),        "км/год",    "#a3e635", scroll);
    m_tInstBoost = new StatTile(tr("Тиск\nнаддуву"),   "кПа",       "#f472b6", scroll);
    g0->addWidget(m_tInstLh,    0, 0);
    g0->addWidget(m_tInstL100,  0, 1);
    g0->addWidget(m_tInstSpeed, 0, 2);
    g0->addWidget(m_tInstBoost, 0, 3);
    lay->addLayout(g0);

    // ── Поїздка ──
    auto *tripHeader = new QHBoxLayout();
    tripHeader->addWidget(sectionLabel(tr("ПОЇЗДКА"), scroll), 1);
    auto *resetBtn = new QPushButton(tr("↺  Скинути"), scroll);
    resetBtn->setFixedSize(90, 24);
    resetBtn->setStyleSheet(
        "QPushButton { background:#162030; color:#5d7a90; border:1px solid #2a3d55;"
        " border-radius:4px; font-size:8pt; }"
        "QPushButton:hover { background:#1e2e44; color:#9aafc2; border-color:#9aafc2; }");
    tripHeader->addWidget(resetBtn);
    lay->addLayout(tripHeader);

    auto *g1 = new QGridLayout(); g1->setSpacing(10);
    m_tTripFuel = new StatTile(tr("Витрачено\nпалива"),  "л",       "#fb923c", scroll);
    m_tTripDist = new StatTile(tr("Пройдено"),           "км",      "#f38ba8", scroll);
    m_tTripTime = new StatTile(tr("Час\nроботи"),        "год",     "#cba6f7", scroll);
    m_tTripAvg  = new StatTile(tr("Ср. розхід"),         "л/100км", "#fab387", scroll);
    g1->addWidget(m_tTripFuel, 0, 0);
    g1->addWidget(m_tTripDist, 0, 1);
    g1->addWidget(m_tTripTime, 0, 2);
    g1->addWidget(m_tTripAvg,  0, 3);
    lay->addLayout(g1);

    // ── Загалом ──
    lay->addWidget(sectionLabel(tr("ЗА ВЕСЬ ЧАС"), scroll));
    auto *g2 = new QGridLayout(); g2->setSpacing(10);
    m_tLifeFuel = new StatTile(tr("Всього\nпалива"),     "л",       "#a3e635", scroll);
    m_tLifeDist = new StatTile(tr("Загальний\nпробіг"),  "км",      "#94e2d5", scroll);
    m_tLifeTime = new StatTile(tr("Моточаси"),           "год",     "#89dceb", scroll);
    m_tLifeAvg  = new StatTile(tr("Ср. розхід\n(загал)"), "л/100км","#74c7ec", scroll);
    g2->addWidget(m_tLifeFuel, 0, 0);
    g2->addWidget(m_tLifeDist, 0, 1);
    g2->addWidget(m_tLifeTime, 0, 2);
    g2->addWidget(m_tLifeAvg,  0, 3);
    lay->addLayout(g2);

    lay->addWidget(m_statusLbl);
    lay->addStretch();

    refreshTrip();
    refreshLifetime();

    connect(resetBtn, &QPushButton::clicked, this, &FuelStatsPage::resetTrip);
}

// ──────────────────────────────────────────────────
void FuelStatsPage::onConnected()
{
    m_active     = true;
    m_lastAccMs  = QDateTime::currentMSecsSinceEpoch();
    m_hasFuelPid = false;
    m_statusLbl->hide();
}

void FuelStatsPage::onDisconnected()
{
    m_active = false;
    if (m_lastAccMs > 0) {
        accumulate(QDateTime::currentMSecsSinceEpoch());
        saveLifetime();
    }
    m_statusLbl->show();
    m_tInstLh->setInactive();
    m_tInstL100->setInactive();
    m_tInstSpeed->setInactive();
    m_tInstBoost->setInactive();
}

void FuelStatsPage::onPidUpdated(uint8_t pid, double value)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    switch (pid) {
    case 0x0D:
        accumulate(now);
        m_speedKmh = value;
        break;
    case 0x5E:
        m_fuelRateLh = value;
        m_hasFuelPid = true;
        break;
    case 0x10:
        m_mafGs = value;
        if (!m_hasFuelPid) {
            // Fallback: estimate fuel rate from MAF
            // fuel_rate(L/h) = MAF(g/s) / AFR / density * 3600
            // AFR=14.7, density=0.745 kg/L  →  factor ≈ 0.329
            m_fuelRateLh = m_mafGs * 0.329;
        }
        break;
    case 0x0B: m_mapKpa  = value; break;
    case 0x33: m_baroKpa = value; break;
    default: break;
    }

    refreshInstant();
}

// ──────────────────────────────────────────────────
void FuelStatsPage::accumulate(qint64 nowMs)
{
    if (!m_active || m_lastAccMs == 0) { m_lastAccMs = nowMs; return; }

    double dtH = (nowMs - m_lastAccMs) / 3600000.0;
    m_lastAccMs = nowMs;

    if (dtH <= 0.0 || dtH > 0.1) return; // ignore huge gaps (>6 min)

    m_tripDistKm += m_speedKmh * dtH;
    m_tripFuelL  += m_fuelRateLh * dtH;
    m_tripTimeH  += dtH;

    m_lifeDistKm += m_speedKmh * dtH;
    m_lifeFuelL  += m_fuelRateLh * dtH;
    m_lifeTimeH  += dtH;

    refreshTrip();
    refreshLifetime();
    saveLifetime();
}

// ──────────────────────────────────────────────────
void FuelStatsPage::refreshInstant()
{
    m_tInstLh->setValue(QString::number(m_fuelRateLh, 'f', 1));
    m_tInstSpeed->setValue(QString::number(m_speedKmh, 'f', 0));

    if (m_speedKmh > 2.0)
        m_tInstL100->setValue(
            QString::number(m_fuelRateLh / m_speedKmh * 100.0, 'f', 1));
    else
        m_tInstL100->setValue("—");

    double boost = m_mapKpa - m_baroKpa;
    m_tInstBoost->setValue(QString("%1").arg(boost, 0, 'f', 1));
}

void FuelStatsPage::refreshTrip()
{
    m_tTripFuel->setValue(QString::number(m_tripFuelL,  'f', 2));
    m_tTripDist->setValue(QString::number(m_tripDistKm, 'f', 1));

    int totalMin = static_cast<int>(m_tripTimeH * 60);
    m_tTripTime->setValue(QString("%1:%2")
        .arg(totalMin / 60)
        .arg(totalMin % 60, 2, 10, QChar('0')));

    if (m_tripDistKm > 0.1)
        m_tTripAvg->setValue(
            QString::number(m_tripFuelL / m_tripDistKm * 100.0, 'f', 1));
    else
        m_tTripAvg->setInactive();
}

void FuelStatsPage::refreshLifetime()
{
    m_tLifeFuel->setValue(QString::number(m_lifeFuelL,  'f', 1));
    m_tLifeDist->setValue(QString::number(m_lifeDistKm, 'f', 0));
    m_tLifeTime->setValue(QString::number(m_lifeTimeH,  'f', 1));

    if (m_lifeDistKm > 0.5)
        m_tLifeAvg->setValue(
            QString::number(m_lifeFuelL / m_lifeDistKm * 100.0, 'f', 1));
    else
        m_tLifeAvg->setInactive();
}

// ──────────────────────────────────────────────────
void FuelStatsPage::resetTrip()
{
    m_tripFuelL  = 0.0;
    m_tripDistKm = 0.0;
    m_tripTimeH  = 0.0;
    refreshTrip();
}

void FuelStatsPage::loadLifetime()
{
    QSettings s("ObdOfflineAnalyzer", "FuelStats");
    m_lifeFuelL  = s.value("lifeFuelL",  0.0).toDouble();
    m_lifeDistKm = s.value("lifeDistKm", 0.0).toDouble();
    m_lifeTimeH  = s.value("lifeTimeH",  0.0).toDouble();
}

void FuelStatsPage::saveLifetime()
{
    QSettings s("ObdOfflineAnalyzer", "FuelStats");
    s.setValue("lifeFuelL",  m_lifeFuelL);
    s.setValue("lifeDistKm", m_lifeDistKm);
    s.setValue("lifeTimeH",  m_lifeTimeH);
}
