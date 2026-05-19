#include "homescreen.h"

#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QFrame>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QStyleOption>

// ──────────────────────────────────────────────────
// TileButton  — glass card matching .tile in home.css
// ──────────────────────────────────────────────────
class TileButton : public QWidget
{
    Q_OBJECT
public:
    TileButton(const QString &icon, const QString &title, const QString &desc,
               const QString &num,  int pageIdx, QWidget *parent = nullptr)
        : QWidget(parent), m_pageIdx(pageIdx)
    {
        setMinimumSize(200, 168);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);

        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(22, 22, 22, 18);
        lay->setSpacing(0);

        auto *topRow = new QHBoxLayout();
        topRow->setSpacing(0);

        auto *iconLbl = new QLabel(icon, this);
        iconLbl->setFixedSize(56, 56);
        iconLbl->setAlignment(Qt::AlignCenter);
        iconLbl->setFont(QFont("Segoe UI Symbol", 22));
        iconLbl->setStyleSheet(
            "QLabel {"
            " background: qlineargradient(x1:0.3, y1:0, x2:1, y2:1,"
            "  stop:0 rgba(108,182,255,46), stop:1 rgba(45,111,212,15));"
            " border: 1px solid rgba(108,182,255,56);"
            " border-radius: 14px; color: #6cb6ff; }");

        auto *numLbl = new QLabel(num, this);
        numLbl->setStyleSheet(
            "color:#5e7689;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:8px; letter-spacing:3px; background:transparent;");
        numLbl->setAlignment(Qt::AlignRight | Qt::AlignTop);

        topRow->addWidget(iconLbl);
        topRow->addStretch();
        topRow->addWidget(numLbl);

        auto *titleLbl = new QLabel(title, this);
        titleLbl->setStyleSheet(
            "color:#eef2f6; font-size:14px; font-weight:700;"
            " letter-spacing:-0.01em; background:transparent;"
            " padding-top:16px; padding-bottom:4px;");
        titleLbl->setWordWrap(true);

        auto *descLbl = new QLabel(desc, this);
        descLbl->setStyleSheet(
            "color:#7d9ab3; font-size:9pt; line-height:1.5;"
            " background:transparent;");
        descLbl->setWordWrap(true);

        auto *goLbl = new QLabel(
            QString::fromUtf8("\xd0\x92\xd1\x96\xd0\xb4\xd0\xba\xd1\x80\xd0\xb8\xd1\x82\xd0\xb8  \xe2\x86\x92"),
            this);
        goLbl->setStyleSheet(
            "color:#6cb6ff;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:8px; letter-spacing:3px; background:transparent;"
            " padding-top:10px;");

        lay->addLayout(topRow);
        lay->addWidget(titleLbl);
        lay->addWidget(descLbl, 1);
        lay->addWidget(goLbl);
    }

signals:
    void clicked(int pageIdx);

protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton) emit clicked(m_pageIdx);
        QWidget::mousePressEvent(e);
    }
    void enterEvent(QEnterEvent *) override { m_hover = true;  update(); }
    void leaveEvent(QEvent *)      override { m_hover = false; update(); }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        QLinearGradient bg(0, 0, 0, height());
        if (m_hover) {
            bg.setColorAt(0.0, QColor(125, 154, 179, 26));
            bg.setColorAt(1.0, QColor(125, 154, 179, 10));
        } else {
            bg.setColorAt(0.0, QColor(125, 154, 179, 15));
            bg.setColorAt(1.0, QColor(125, 154, 179,  5));
        }

        QColor border = m_hover
            ? QColor(108, 182, 255, 71)
            : QColor(216, 224, 231, 20);

        p.setBrush(bg);
        p.setPen(QPen(border, 1.0));
        p.drawRoundedRect(QRectF(0.5, 0.5, width() - 1, height() - 1), 16.0, 16.0);

        QRadialGradient glow(width() * 0.82f, height() * -0.25f, width() * 0.62f);
        glow.setColorAt(0.0, QColor(108, 182, 255, m_hover ? 28 : 18));
        glow.setColorAt(1.0, QColor(108, 182, 255, 0));
        p.setBrush(glow);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(0, 0, width(), height()), 16.0, 16.0);
    }

private:
    int  m_pageIdx;
    bool m_hover = false;
};

#include "homescreen.moc"

// ──────────────────────────────────────────────────
// Quick-stat card helper  (glass card with label/value/meta)
// ──────────────────────────────────────────────────
namespace {

QFrame *makeQuickStat(const QString &label,
                      QLabel **outValue, QLabel **outMeta,
                      QColor accentColor = QColor(0xee, 0xf2, 0xf6))
{
    auto *card = new QFrame;
    card->setObjectName("qsCard");
    card->setStyleSheet(
        "QFrame#qsCard {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.07);"
        " border-radius: 12px; }");
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(16, 14, 16, 14);
    lay->setSpacing(4);

    auto *l = new QLabel(label.toUpper(), card);
    l->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:8pt; letter-spacing:2px; background:transparent;");

    auto *v = new QLabel(QString(QChar(0x2014)), card);
    v->setStyleSheet(
        QString(
            "color:%1;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:18pt; font-weight:600; background:transparent;")
            .arg(accentColor.name()));

    auto *m = new QLabel(QString(), card);
    m->setStyleSheet("color:#5e7689; font-size:9pt; background:transparent;");
    m->setWordWrap(false);

    lay->addWidget(l);
    lay->addWidget(v);
    lay->addWidget(m);

    if (outValue) *outValue = v;
    if (outMeta)  *outMeta  = m;
    return card;
}

} // namespace

// ──────────────────────────────────────────────────
// HomeScreen
// ──────────────────────────────────────────────────
HomeScreen::HomeScreen(QWidget *parent) : QWidget(parent)
{
    setStyleSheet("HomeScreen { background-color: #070a0e; }");

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea { background:transparent; border:none; }");
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *inner = new QWidget(scroll);
    inner->setStyleSheet("background:transparent;");
    scroll->setWidget(inner);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(scroll);

    auto *content = new QVBoxLayout(inner);
    content->setContentsMargins(28, 24, 28, 28);
    content->setSpacing(0);

    // ── Hero ──
    auto *hero = new QWidget(inner);
    auto *heroLay = new QVBoxLayout(hero);
    heroLay->setContentsMargins(0, 0, 0, 24);
    heroLay->setSpacing(0);

    auto *eyebrow = new QLabel(
        QString::fromUtf8("\xe2\x97\x89  OBD-II \xc2\xb7 ELM327 \xc2\xb7 OFFLINE"),
        inner);
    eyebrow->setStyleSheet(
        "color:#6cb6ff;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:9px; letter-spacing:3px;"
        " padding:5px 12px;"
        " border:1px solid rgba(108,182,255,0.25);"
        " border-radius:999px;"
        " background:rgba(108,182,255,0.05);");
    eyebrow->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    auto *titleLbl = new QLabel(inner);
    titleLbl->setTextFormat(Qt::RichText);
    titleLbl->setText(
        "<span style='color:#eef2f6;'>OBD </span>"
        "<span style='color:#6cb6ff;'>Offline</span>"
        "<span style='color:#eef2f6;'> Analyzer</span>");
    QFont heroFont("Segoe UI", 36, QFont::ExtraBold);
    heroFont.setLetterSpacing(QFont::PercentageSpacing, 96);
    titleLbl->setFont(heroFont);
    titleLbl->setStyleSheet("background:transparent; padding:10px 0 6px 0;");

    auto *subLbl = new QLabel(
        QString::fromUtf8(
            "\xd0\x90\xd0\xbd\xd0\xb0\xd0\xbb\xd1\x96\xd0\xb7 "
            "\xd0\xb4\xd1\x96\xd0\xb0\xd0\xb3\xd0\xbd\xd0\xbe\xd1\x81\xd1\x82\xd0\xb8\xd1\x87\xd0\xbd\xd0\xb8\xd1\x85 "
            "\xd0\xb4\xd0\xb0\xd0\xbd\xd0\xb8\xd1\x85 OBD-II \xe2\x80\x94 "
            "\xd0\xb1\xd0\xb5\xd0\xb7 \xd0\xbf\xd1\x96\xd0\xb4\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87\xd0\xb5\xd0\xbd\xd0\xbd\xd1\x8f "
            "\xd0\xb0\xd0\xb1\xd0\xbe \xd0\xb2 \xd1\x80\xd0\xb5\xd0\xb6\xd0\xb8\xd0\xbc\xd1\x96 "
            "\xd1\x80\xd0\xb5\xd0\xb0\xd0\xbb\xd1\x8c\xd0\xbd\xd0\xbe\xd0\xb3\xd0\xbe \xd1\x87\xd0\xb0\xd1\x81\xd1\x83."
        ), inner);
    subLbl->setStyleSheet(
        "color:#8ea3b6; font-size:11pt; line-height:1.55;"
        " background:transparent; padding-bottom:4px;");

    heroLay->addWidget(eyebrow);
    heroLay->addWidget(titleLbl);
    heroLay->addWidget(subLbl);

    // ── Tile grid ──
    struct TileDef {
        const char *icon; const char *title; const char *desc; const char *num; int page;
    };
    const TileDef defs[] = {
        { "\xe2\x8f\xba",
          "\xd0\x90\xd0\xbd\xd0\xb0\xd0\xbb\xd1\x96\xd0\xb7 CSV",
          "\xd0\x97\xd0\xb0\xd0\xb2\xd0\xb0\xd0\xbd\xd1\x82\xd0\xb0\xd0\xb6\xd0\xb8\xd1\x82\xd0\xb8 \xd1\x82\xd0\xb0 \xd0\xb2\xd1\x96\xd0\xb7\xd1\x83\xd0\xb0\xd0\xbb\xd1\x96\xd0\xb7\xd1\x83\xd0\xb2\xd0\xb0\xd1\x82\xd0\xb8 \xd0\xbb\xd0\xbe\xd0\xb3 \xd0\xb4\xd0\xb0\xd0\xbd\xd0\xb8\xd1\x85",
          "01", 1 },
        { "\xe2\x98\xb0",
          "\xd0\x94\xd0\xb0\xd1\x82\xd1\x87\xd0\xb8\xd0\xba\xd0\xb8",
          "\xd0\x92\xd1\x81\xd1\x96 PID-\xd0\xb7\xd0\xbd\xd0\xb0\xd1\x87\xd0\xb5\xd0\xbd\xd0\xbd\xd1\x8f OBD-II \xd0\xb2 \xd1\x80\xd0\xb5\xd0\xb0\xd0\xbb\xd1\x8c\xd0\xbd\xd0\xbe\xd0\xbc\xd1\x83 \xd1\x87\xd0\xb0\xd1\x81\xd1\x96",
          "02", 2 },
        { "\xe2\x97\x89",
          "\xd0\x9f\xd0\xb0\xd0\xbd\xd0\xb5\xd0\xbb\xd1\x8c \xd0\xbf\xd1\x80\xd0\xb8\xd0\xbb\xd0\xb0\xd0\xb4\xd1\x96\xd0\xb2",
          "\xd0\x93\xd0\xb0\xd1\x83\xd0\xb3\xd0\xb8, \xd0\xbc\xd1\x96\xd0\xbd\xd1\x96-\xd0\xba\xd0\xb0\xd1\x80\xd1\x82\xd0\xb8 \xd1\x82\xd0\xb0 \xd0\xb6\xd0\xb8\xd0\xb2\xd1\x96 \xd0\xbf\xd0\xbe\xd0\xba\xd0\xb0\xd0\xb7\xd0\xbd\xd0\xb8\xd0\xba\xd0\xb8",
          "03", 3 },
        { "\xe2\x9a\xa0",
          "\xd0\x9a\xd0\xbe\xd0\xb4\xd0\xb8 DTC",
          "\xd0\xa7\xd0\xb8\xd1\x82\xd0\xb0\xd0\xbd\xd0\xbd\xd1\x8f, \xd0\xb4\xd0\xb5\xd0\xba\xd0\xbe\xd0\xb4\xd1\x83\xd0\xb2\xd0\xb0\xd0\xbd\xd0\xbd\xd1\x8f \xd1\x82\xd0\xb0 \xd0\xbe\xd1\x87\xd0\xb8\xd1\x89\xd0\xb5\xd0\xbd\xd0\xbd\xd1\x8f \xd0\xbf\xd0\xbe\xd0\xbc\xd0\xb8\xd0\xbb\xd0\xbe\xd0\xba",
          "04", 4 },
        { "\xe2\x86\x97",
          "\xd0\xa2\xd0\xb5\xd1\x81\xd1\x82 \xd0\xbf\xd1\x80\xd0\xb8\xd1\x81\xd0\xba\xd0\xbe\xd1\x80\xd0\xb5\xd0\xbd\xd0\xbd\xd1\x8f",
          "0\xe2\x80\x93\x31\x30\x30 \xd0\xba\xd0\xbc/\xd0\xb3\xd0\xbe\xd0\xb4, \xd0\xb0\xd0\xb2\xd1\x82\xd0\xbe\xd0\xbc\xd0\xb0\xd1\x82\xd0\xb8\xd1\x87\xd0\xbd\xd0\xb8\xd0\xb9 \xd0\xb7\xd0\xb0\xd0\xbf\xd1\x83\xd1\x81\xd0\xba",
          "05", 5 },
        { "\xe2\x9b\xbd",
          "\xd0\x9f\xd0\xb0\xd0\xbb\xd0\xb8\xd0\xb2\xd0\xbd\xd0\xb0 \xd1\x81\xd1\x82\xd0\xb0\xd1\x82\xd0\xb8\xd1\x81\xd1\x82\xd0\xb8\xd0\xba\xd0\xb0",
          "\xd0\x92\xd0\xb8\xd1\x82\xd1\x80\xd0\xb0\xd1\x82\xd0\xb0, \xd0\xb5\xd1\x84\xd0\xb5\xd0\xba\xd1\x82\xd0\xb8\xd0\xb2\xd0\xbd\xd1\x96\xd1\x81\xd1\x82\xd1\x8c \xd1\x96 \xd0\xb3\xd1\x80\xd0\xb0\xd1\x84\xd1\x96\xd0\xba\xd0\xb8",
          "06", 6 },
    };

    auto *grid = new QGridLayout();
    grid->setSpacing(16);
    grid->setContentsMargins(0, 0, 0, 24);

    for (int i = 0; i < 6; ++i) {
        auto *tile = new TileButton(
            QString::fromUtf8(defs[i].icon),
            QString::fromUtf8(defs[i].title),
            QString::fromUtf8(defs[i].desc),
            defs[i].num,
            defs[i].page,
            inner);
        connect(tile, &TileButton::clicked, this, &HomeScreen::tileClicked);
        grid->addWidget(tile, i / 3, i % 3);
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);

    // ── Quick-stats strip (NEW) ──
    auto *strip = new QGridLayout();
    strip->setSpacing(14);
    strip->setContentsMargins(0, 0, 0, 0);

    QLabel *_meta = nullptr;
    auto *adapterCard = makeQuickStat(
        QString::fromUtf8("\xd0\xa1\xd1\x82\xd0\xb0\xd0\xbd \xd0\xb0\xd0\xb4\xd0\xb0\xd0\xbf\xd1\x82\xd0\xb5\xd1\x80\xd0\xb0"),
        &m_qsAdapter, &m_qsAdapterMeta, QColor(0x6c, 0xb6, 0xff));
    m_qsAdapter->setText(QString::fromUtf8("Standby"));
    m_qsAdapterMeta->setText(QString::fromUtf8(
        "\xd0\x9e\xd1\x87\xd1\x96\xd0\xba\xd1\x83\xd0\xb2\xd0\xb0\xd0\xbd\xd0\xbd\xd1\x8f \xd0\xbf\xd1\x96\xd0\xb4\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87\xd0\xb5\xd0\xbd\xd0\xbd\xd1\x8f"));

    auto *rpmCard = makeQuickStat(
        QString::fromUtf8("\xd0\x9f\xd0\xbe\xd1\x82\xd0\xbe\xd1\x87\xd0\xbd\xd1\x96 \xd0\xbe\xd0\xb1\xd0\xb5\xd1\x80\xd1\x82\xd0\xb8"),
        &m_qsRpm, &_meta);
    _meta->setText(QString::fromUtf8(
        "\xd0\x94\xd0\xb2\xd0\xb8\xd0\xb3\xd1\x83\xd0\xbd \xd0\xbd\xd0\xb5 \xd0\xbf\xd1\x96\xd0\xb4\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87\xd0\xb5\xd0\xbd\xd0\xbe"));

    auto *speedCard = makeQuickStat(
        QString::fromUtf8("\xd0\xa8\xd0\xb2\xd0\xb8\xd0\xb4\xd0\xba\xd1\x96\xd1\x81\xd1\x82\xd1\x8c"),
        &m_qsSpeed, &_meta);
    _meta->setText(QString::fromUtf8(
        "\xd0\x9b\xd1\x96\xd0\xbc\xd1\x96\xd1\x82\xd0\xb5\xd1\x80 \xd0\xbd\xd0\xb5 \xd0\xb7\xd0\xb0\xd0\xb4\xd1\x96\xd1\x8f\xd0\xbd\xd0\xbe"));

    auto *dtcCard = makeQuickStat(
        QString::fromUtf8("\xd0\x90\xd0\xba\xd1\x82\xd0\xb8\xd0\xb2\xd0\xbd\xd1\x96 DTC"),
        &m_qsDtc, &m_qsDtcMeta, QColor(0xfb, 0xbf, 0x24));
    m_qsDtc->setText("0");
    m_qsDtcMeta->setText(QString::fromUtf8("\xd0\x9d\xd0\xb5 \xd1\x81\xd0\xba\xd0\xb0\xd0\xbd\xd0\xbe\xd0\xb2\xd0\xb0\xd0\xbd\xd0\xbe"));

    strip->addWidget(adapterCard, 0, 0);
    strip->addWidget(rpmCard,     0, 1);
    strip->addWidget(speedCard,   0, 2);
    strip->addWidget(dtcCard,     0, 3);
    strip->setColumnStretch(0, 1);
    strip->setColumnStretch(1, 1);
    strip->setColumnStretch(2, 1);
    strip->setColumnStretch(3, 1);

    content->addWidget(hero);
    content->addLayout(grid);
    content->addLayout(strip);
    content->addStretch();
}

// ─── Public slots (wire from MainWindow if you want live values) ───
void HomeScreen::onPidUpdated(uint8_t pid, double value)
{
    if (pid == 0x0C && m_qsRpm)   m_qsRpm->setText(QString::number(qRound(value)));
    if (pid == 0x0D && m_qsSpeed) m_qsSpeed->setText(QString::number(qRound(value)));
}

void HomeScreen::onConnected(const QString &portName)
{
    if (m_qsAdapter)     m_qsAdapter->setText("Online");
    if (m_qsAdapterMeta) m_qsAdapterMeta->setText(QString::fromUtf8("ELM327 \xc2\xb7 ") + portName);
}

void HomeScreen::onDisconnected()
{
    if (m_qsAdapter)     m_qsAdapter->setText("Standby");
    if (m_qsAdapterMeta) m_qsAdapterMeta->setText(QString::fromUtf8(
        "\xd0\x9e\xd1\x87\xd1\x96\xd0\xba\xd1\x83\xd0\xb2\xd0\xb0\xd0\xbd\xd0\xbd\xd1\x8f \xd0\xbf\xd1\x96\xd0\xb4\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87\xd0\xb5\xd0\xbd\xd0\xbd\xd1\x8f"));
    if (m_qsRpm)   m_qsRpm->setText(QString(QChar(0x2014)));
    if (m_qsSpeed) m_qsSpeed->setText(QString(QChar(0x2014)));
}

void HomeScreen::onDtcCountChanged(int total, int crit)
{
    if (m_qsDtc)     m_qsDtc->setText(QString::number(total));
    if (m_qsDtcMeta) m_qsDtcMeta->setText(QString("%1 крит.").arg(crit));
}
