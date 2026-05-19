#include "dashboardpage.h"
#include "obdpids.h"

#include <QPainter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainterPath>
#include <QLinearGradient>
#include <QFont>
#include <QFontMetricsF>
#include <QtMath>
#include <algorithm>
#include <cmath>

// ══════════════════════════════════════════════════
//  ArcGauge  (unchanged from original — kept verbatim)
// ══════════════════════════════════════════════════
ArcGauge::ArcGauge(const QString &label, const QString &unit,
                   double minVal, double maxVal,
                   const QVector<ArcZone> &zones,
                   double redline, QWidget *parent)
    : QWidget(parent), m_label(label), m_unit(unit),
      m_min(minVal), m_max(maxVal), m_redline(redline),
      m_zones(zones)
{
    setMinimumSize(150, 150);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    setAttribute(Qt::WA_OpaquePaintEvent);
}

QSize ArcGauge::sizeHint()        const { return {220, 220}; }
QSize ArcGauge::minimumSizeHint() const { return {150, 150}; }

void ArcGauge::setValue(double val)
{
    m_val    = std::max(m_min, std::min(m_max, val));
    m_active = true;
    update();
}

void ArcGauge::setInactive()
{
    m_active = false;
    m_val    = m_min;
    update();
}

void ArcGauge::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    p.fillRect(rect(), QColor(0x07, 0x0a, 0x0e));

    const double sz   = std::min(width(), height());
    const double cx   = width()  / 2.0;
    const double cy   = height() / 2.0;
    const double r    = sz / 2.0 - 18.0;
    const double arcR = r - 6.0;

    auto pt = [&](double deg, double radius) -> QPointF {
        double rad = qDegreesToRadians(deg);
        return QPointF(cx + radius * std::cos(rad), cy - radius * std::sin(rad));
    };

    // Bezel
    QRadialGradient bezel(cx, cy - r * 0.2, (r + 14.0) * 1.1);
    bezel.setColorAt(0.0, QColor(125, 154, 179, 46));
    bezel.setColorAt(0.6, QColor(7,   10,  14,  102));
    bezel.setColorAt(1.0, QColor(0,   0,   0,   153));
    p.setBrush(bezel);
    p.setPen(QPen(QColor(216, 224, 231, 26), 1.0));
    p.drawEllipse(QPointF(cx, cy), r + 14.0, r + 14.0);

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(216, 224, 231, 10), 1.0));
    p.drawEllipse(QPointF(cx, cy), r + 10.0, r + 10.0);

    // Face
    QRadialGradient face(cx, cy - r * 0.2, (r + 4.0) * 1.0);
    face.setColorAt(0.0, QColor(24, 33, 44, 242));
    face.setColorAt(1.0, QColor( 7, 10, 14, 242));
    p.setBrush(face);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(cx, cy), r + 4.0, r + 4.0);

    const QRectF arcRect(cx - arcR, cy - arcR, 2.0 * arcR, 2.0 * arcR);
    p.setPen(QPen(QColor(125, 154, 179, 26), 6.0, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(arcRect, 225 * 16, -270 * 16);

    for (const ArcZone &z : m_zones) {
        double f0 = std::max(0.0, std::min(1.0, (z.from - m_min) / (m_max - m_min)));
        double f1 = std::max(0.0, std::min(1.0, (z.to   - m_min) / (m_max - m_min)));
        int sa16  = static_cast<int>((225.0 - f0 * 270.0) * 16);
        int sp16  = static_cast<int>(-(f1 - f0) * 270.0 * 16);
        QColor zc = z.color; zc.setAlpha(191);
        p.setPen(QPen(zc, 3.0, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arcRect, sa16, sp16);
    }

    const int nTicks = 9;
    for (int i = 0; i < nTicks; ++i) {
        double t      = static_cast<double>(i) / (nTicks - 1);
        double ang    = 225.0 - t * 270.0;
        bool   major  = (i % 2 == 0);
        double outerR = r - 4.0;
        double innerR = major ? (r - 18.0) : (r - 11.0);

        p.setPen(QPen(
            major ? QColor(216, 224, 231, 115) : QColor(216, 224, 231, 46),
            major ? 1.4 : 1.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(pt(ang, outerR), pt(ang, innerR));

        if (major) {
            double rawVal = m_min + (m_max - m_min) * t;
            QString txt;
            if (rawVal >= 1000.0 && std::fmod(rawVal, 1000.0) < 0.5)
                txt = QString::number(qRound(rawVal / 1000.0));
            else if (rawVal >= 1000.0)
                txt = QString::number(rawVal / 1000.0, 'f', 1);
            else
                txt = QString::number(qRound(rawVal));

            QFont lf("JetBrains Mono");
            lf.setPointSizeF(std::max(6.0, sz * 0.038));
            p.setFont(lf);
            p.setPen(QColor(216, 224, 231, 115));
            QPointF lpt = pt(ang, r - 30.0);
            p.drawText(QRectF(lpt.x() - 18, lpt.y() - 8, 36, 16), Qt::AlignCenter, txt);
        }
    }

    if (m_active) {
        double frac = (m_max > m_min) ? (m_val - m_min) / (m_max - m_min) : 0.0;
        frac = std::max(0.0, std::min(1.0, frac));
        int sp16 = static_cast<int>(-frac * 270.0 * 16);

        bool over  = (m_redline > 0) && (m_val > m_redline);
        QColor arc = over ? QColor(255, 107, 122, 242) : QColor(108, 182, 255, 242);

        if (sp16 < 0) {
            QColor g1 = arc; g1.setAlpha(22);
            p.setPen(QPen(g1, 14.0, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(arcRect, 225 * 16, sp16);
            QColor g2 = arc; g2.setAlpha(55);
            p.setPen(QPen(g2, 7.0, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(arcRect, 225 * 16, sp16);
            p.setPen(QPen(arc, 3.0, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(arcRect, 225 * 16, sp16);
        }

        double ang   = 225.0 - frac * 270.0;
        QPointF tip  = pt(ang, arcR - 10.0);
        QPointF tail = pt(ang + 180.0, 8.0);

        QColor ng = arc; ng.setAlpha(80);
        p.setPen(QPen(ng, 5.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(tail, tip);
        p.setPen(QPen(QColor(108, 182, 255, 242), 2.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(tail, tip);

        p.setBrush(QColor(0x0a, 0x0e, 0x14));
        p.setPen(QPen(QColor(108, 182, 255, 153), 1.2));
        p.drawEllipse(QPointF(cx, cy), 7.0, 7.0);
        QColor dot = arc; dot.setAlpha(200);
        p.setBrush(dot);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(cx, cy), 3.5, 3.5);
    }

    QFont vf("JetBrains Mono");
    vf.setPointSizeF(std::max(8.0, sz * 0.09));
    vf.setWeight(QFont::DemiBold);
    p.setFont(vf);
    p.setPen(m_active ? QColor(0xee, 0xf2, 0xf6) : QColor(0x28, 0x32, 0x44));
    QString s = m_active ? QString::number(static_cast<int>(m_val)) : QString(QChar(0x2014));
    p.drawText(QRectF(0, cy + sz * 0.095, width(), sz * 0.13), Qt::AlignCenter, s);

    QFont uf("JetBrains Mono");
    uf.setPointSizeF(std::max(5.5, sz * 0.038));
    p.setFont(uf);
    p.setPen(m_active ? QColor(0xd8, 0xe0, 0xe7, 120) : QColor(0x28, 0x32, 0x44));
    p.drawText(QRectF(0, cy + sz * 0.225, width(), sz * 0.07), Qt::AlignCenter, m_unit.toUpper());

    QFont lf("JetBrains Mono");
    lf.setPointSizeF(std::max(5.0, sz * 0.034));
    p.setFont(lf);
    p.setPen(m_active ? QColor(108, 182, 255, 140) : QColor(0x1e, 0x26, 0x32));
    p.drawText(QRectF(0, cy + sz * 0.305, width(), sz * 0.07), Qt::AlignCenter, m_label.toUpper());
}

// ══════════════════════════════════════════════════
//  Sparkline  (NEW — from HTML prototype)
// ══════════════════════════════════════════════════
Sparkline::Sparkline(QColor color, QWidget *parent)
    : QWidget(parent), m_color(color)
{
    setMinimumHeight(28);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void Sparkline::pushValue(double v)
{
    m_data.append(v);
    while (m_data.size() > MAX_POINTS) m_data.removeFirst();
    update();
}

void Sparkline::clear()
{
    m_data.clear();
    update();
}

void Sparkline::paintEvent(QPaintEvent *)
{
    if (m_data.size() < 2) return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const double w = width(), h = height();
    const double pad = 3.0;
    double mn = *std::min_element(m_data.cbegin(), m_data.cend());
    double mx = *std::max_element(m_data.cbegin(), m_data.cend());
    double rng = (mx - mn); if (rng < 1e-9) rng = 1.0;
    double stepX = (w - pad * 2) / (m_data.size() - 1);

    QVector<QPointF> pts;
    pts.reserve(m_data.size());
    for (int i = 0; i < m_data.size(); ++i) {
        double x = pad + i * stepX;
        double y = h - pad - (m_data[i] - mn) / rng * (h - pad * 2);
        pts.push_back({x, y});
    }

    // Filled area
    QPainterPath area;
    area.moveTo(pts.first());
    for (int i = 1; i < pts.size(); ++i) area.lineTo(pts[i]);
    area.lineTo(pts.last().x(), h - pad);
    area.lineTo(pts.first().x(), h - pad);
    area.closeSubpath();

    QLinearGradient grad(0, 0, 0, h);
    QColor c1 = m_color; c1.setAlphaF(0.30);
    QColor c2 = m_color; c2.setAlphaF(0.0);
    grad.setColorAt(0, c1);
    grad.setColorAt(1, c2);
    p.setBrush(grad);
    p.setPen(Qt::NoPen);
    p.drawPath(area);

    // Line
    QPainterPath line;
    line.moveTo(pts.first());
    for (int i = 1; i < pts.size(); ++i) line.lineTo(pts[i]);
    p.setBrush(Qt::NoBrush);
    QColor glow = m_color; glow.setAlphaF(0.5);
    p.setPen(QPen(glow, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(line);
    p.setPen(QPen(m_color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(line);
}

// ══════════════════════════════════════════════════
//  MiniCard  (enhanced: + Sparkline)
// ══════════════════════════════════════════════════
MiniCard::MiniCard(const QString &title, const QString &unit,
                   double minVal, double maxVal, QColor accent, QWidget *parent)
    : QWidget(parent), m_title(title), m_unit(unit),
      m_min(minVal), m_max(maxVal), m_accent(accent)
{
    setMinimumHeight(110);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(18, 14, 18, 14);
    lay->setSpacing(4);

    m_titleLbl = new QLabel(title.toUpper(), this);
    m_titleLbl->setStyleSheet(
        "color: rgba(125,154,179,255);"
        "font-family: 'JetBrains Mono','Consolas','Courier New',monospace;"
        "font-size: 8pt; letter-spacing: 3px; background: transparent;");

    m_valueLbl = new QLabel(QString(QChar(0x2014)), this);
    m_valueLbl->setStyleSheet(
        "color: #283244;"
        "font-family: 'JetBrains Mono','Consolas','Courier New',monospace;"
        "font-size: 17pt; font-weight: 600; background: transparent;");

    m_spark = new Sparkline(accent, this);
    m_spark->setFixedHeight(32);

    lay->addWidget(m_titleLbl);
    lay->addWidget(m_valueLbl);
    lay->addStretch();
    lay->addWidget(m_spark);
}

void MiniCard::setValue(double val)
{
    m_val    = std::max(m_min, std::min(m_max, val));
    m_active = true;
    m_valueLbl->setText(
        QString("%1 <span style='font-size:10pt; color:rgba(125,154,179,255);'>%2</span>")
            .arg(m_val, 0, 'f', 1).arg(m_unit));
    m_valueLbl->setTextFormat(Qt::RichText);
    m_valueLbl->setStyleSheet(
        "color: #eef2f6;"
        "font-family: 'JetBrains Mono','Consolas','Courier New',monospace;"
        "font-size: 17pt; font-weight: 600; background: transparent;");
    m_spark->pushValue(m_val);
    update();
}

void MiniCard::setInactive()
{
    m_active = false;
    m_val    = m_min;
    m_valueLbl->setTextFormat(Qt::PlainText);
    m_valueLbl->setText(QString(QChar(0x2014)));
    m_valueLbl->setStyleSheet(
        "color: #283244;"
        "font-family: 'JetBrains Mono','Consolas','Courier New',monospace;"
        "font-size: 17pt; font-weight: 600; background: transparent;");
    m_spark->clear();
    update();
}

void MiniCard::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Glass background
    QLinearGradient bg(0, 0, 0, height());
    bg.setColorAt(0.0, QColor(125, 154, 179, 15));
    bg.setColorAt(1.0, QColor(125, 154, 179,  5));
    p.setBrush(bg);
    p.setPen(QPen(QColor(216, 224, 231, 20), 1.0));
    p.drawRoundedRect(QRectF(0.5, 0.5, width() - 1.0, height() - 1.0), 14.0, 14.0);

    // Top-right soft glow
    QRadialGradient glow(width() * 0.82, height() * -0.2, width() * 0.55);
    QColor gc = m_accent; gc.setAlphaF(m_active ? 0.10 : 0.05);
    glow.setColorAt(0.0, gc);
    gc.setAlpha(0);
    glow.setColorAt(1.0, gc);
    p.setBrush(glow);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(0, 0, width(), height()), 14.0, 14.0);
}

// ══════════════════════════════════════════════════
//  StatusReadout  (NEW — bottom status strip item)
// ══════════════════════════════════════════════════
StatusReadout::StatusReadout(const QString &label, QWidget *parent) : QWidget(parent)
{
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(3);

    auto *l = new QLabel(label.toUpper(), this);
    l->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:8pt; letter-spacing:2px; background:transparent;");

    m_value = new QLabel(QString(QChar(0x2014)), this);
    m_value->setStyleSheet(
        "color:#283244;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:11pt; font-weight:600; background:transparent;");

    lay->addWidget(l);
    lay->addWidget(m_value);
}

void StatusReadout::setValue(const QString &text)
{
    m_value->setText(text);
    m_value->setStyleSheet(
        "color:#eef2f6;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:11pt; font-weight:600; background:transparent;");
}

void StatusReadout::setInactive()
{
    m_value->setText(QString(QChar(0x2014)));
    m_value->setStyleSheet(
        "color:#283244;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:11pt; font-weight:600; background:transparent;");
}

// ══════════════════════════════════════════════════
//  DashboardPage  (enhanced with status strip)
// ══════════════════════════════════════════════════
DashboardPage::DashboardPage(QWidget *parent) : QWidget(parent)
{
    setStyleSheet("DashboardPage { background-color: #070a0e; }");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(14);

    m_statusLbl = new QLabel(
        tr("OBD не підключено — підключіться через бічну панель"), this);
    m_statusLbl->setAlignment(Qt::AlignCenter);
    m_statusLbl->setStyleSheet(
        "color:#5d7a90; font-size:9pt; background:transparent;"
        "padding:6px; border:1px dashed rgba(108,182,255,0.18); border-radius:8px;");

    auto *mainRow = new QHBoxLayout();
    mainRow->setSpacing(16);

    auto *gaugePanel = new QWidget(this);
    gaugePanel->setObjectName("gaugePanel");
    gaugePanel->setStyleSheet(
        "QWidget#gaugePanel {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.07);"
        " border-radius: 16px; }");

    auto *gaugeRow = new QHBoxLayout(gaugePanel);
    gaugeRow->setContentsMargins(22, 22, 22, 22);
    gaugeRow->setSpacing(10);

    m_rpmGauge = new ArcGauge("Engine RPM", "rpm", 0, 8000, {
        {   0, 5000, QColor(110, 231, 183) },
        {5000, 7000, QColor(251, 191,  36) },
        {7000, 8000, QColor(255, 107, 122) },
    }, 7000.0, this);

    m_speedGauge = new ArcGauge("Speed", "km/h", 0, 240, {}, -1.0, this);

    m_coolGauge = new ArcGauge("Coolant", "\xc2\xb0\x43", 0, 130, {
        { 60,  95, QColor(110, 231, 183) },
        { 95, 110, QColor(251, 191,  36) },
        {110, 130, QColor(255, 107, 122) },
    }, 110.0, this);

    gaugeRow->addWidget(m_rpmGauge,   1);
    gaugeRow->addWidget(m_speedGauge, 1);
    gaugeRow->addWidget(m_coolGauge,  1);

    auto *miniPanel = new QWidget(this);
    auto *miniLay   = new QVBoxLayout(miniPanel);
    miniLay->setContentsMargins(0, 0, 0, 0);
    miniLay->setSpacing(12);

    struct CardDef { uint8_t pid; const char *title; const char *unit; double mn, mx; QColor c; };
    const CardDef defs[] = {
        { 0x04, "Engine Load",   "%",             0, 100, QColor(108,182,255) },
        { 0x0F, "Intake Temp",   "\xc2\xb0\x43", 0, 100, QColor(110,231,183) },
        { 0x11, "Throttle Pos",  "%",             0, 100, QColor(251,191, 36) },
    };
    for (const auto &d : defs) {
        auto *card = new MiniCard(d.title, d.unit, d.mn, d.mx, d.c, miniPanel);
        m_cards[d.pid] = card;
        miniLay->addWidget(card, 1);
    }

    mainRow->addWidget(gaugePanel, 8);
    mainRow->addWidget(miniPanel,  5);

    // ── Bottom status strip ──
    auto *statusStrip = new QWidget(this);
    statusStrip->setObjectName("statusStrip");
    statusStrip->setStyleSheet(
        "QWidget#statusStrip {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.07);"
        " border-radius: 14px; }");
    auto *stripLay = new QHBoxLayout(statusStrip);
    stripLay->setContentsMargins(22, 18, 22, 18);
    stripLay->setSpacing(28);

    m_srMaf      = new StatusReadout("MAF",       statusStrip);
    m_srVoltage  = new StatusReadout("Voltage",   statusStrip);
    m_srFuelRate = new StatusReadout("Fuel Rate", statusStrip);
    m_srFuelTrim = new StatusReadout("Fuel Trim", statusStrip);
    m_srIntake   = new StatusReadout("Intake",    statusStrip);
    m_srEngLoad  = new StatusReadout("Load",      statusStrip);

    stripLay->addWidget(m_srMaf);
    stripLay->addWidget(m_srVoltage);
    stripLay->addWidget(m_srFuelRate);
    stripLay->addWidget(m_srFuelTrim);
    stripLay->addWidget(m_srIntake);
    stripLay->addWidget(m_srEngLoad);
    stripLay->addStretch();

    root->addWidget(m_statusLbl);
    root->addLayout(mainRow, 1);
    root->addWidget(statusStrip);
}

void DashboardPage::onPidUpdated(uint8_t pid, double value)
{
    m_statusLbl->hide();

    if (pid == 0x0C) { m_rpmGauge->setValue(value);   return; }
    if (pid == 0x0D) { m_speedGauge->setValue(value); return; }
    if (pid == 0x05) { m_coolGauge->setValue(value);  return; }

    auto it = m_cards.find(pid);
    if (it != m_cards.end()) it.value()->setValue(value);

    // Status strip
    switch (pid) {
    case 0x10: m_srMaf->setValue(QString("%1 g/s").arg(value, 0, 'f', 1)); break;
    case 0x42: m_srVoltage->setValue(QString("%1 V").arg(value, 0, 'f', 2)); break;
    case 0x5E: m_srFuelRate->setValue(QString("%1 L/h").arg(value, 0, 'f', 2)); break;
    case 0x06: m_srFuelTrim->setValue(QString("%1 %").arg(value, 0, 'f', 1)); break;
    case 0x0F: m_srIntake->setValue(QString("%1 \xc2\xb0\x43").arg(value, 0, 'f', 0)); break;
    case 0x04: m_srEngLoad->setValue(QString("%1 %").arg(value, 0, 'f', 0)); break;
    default: break;
    }
}

void DashboardPage::onDisconnected()
{
    m_statusLbl->show();
    m_rpmGauge->setInactive();
    m_speedGauge->setInactive();
    m_coolGauge->setInactive();
    for (MiniCard *c : m_cards) c->setInactive();
    m_srMaf->setInactive();
    m_srVoltage->setInactive();
    m_srFuelRate->setInactive();
    m_srFuelTrim->setInactive();
    m_srIntake->setInactive();
    m_srEngLoad->setInactive();
}
