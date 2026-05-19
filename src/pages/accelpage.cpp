#include "accelpage.h"
#include "dashboardpage.h"   // ArcGauge

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QTimer>
#include <QTableWidget>
#include <QHeaderView>
#include <QFont>
#include <QDateTime>
#include <algorithm>

namespace {

QFrame *makeGlassCard()
{
    auto *f = new QFrame;
    f->setObjectName("glassCard");
    f->setStyleSheet(
        "QFrame#glassCard {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.07);"
        " border-radius: 16px; }");
    return f;
}

QFrame *makeMark(const QString &label, QLabel **valOut)
{
    auto *f = new QFrame;
    f->setStyleSheet("QFrame { background:transparent; }");
    auto *lay = new QVBoxLayout(f);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(4);
    lay->setAlignment(Qt::AlignCenter);

    auto *v = new QLabel(QString(QChar(0x2014)), f);
    v->setStyleSheet(
        "color:#5e7689;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:22pt; font-weight:600; background:transparent;");
    v->setAlignment(Qt::AlignCenter);

    auto *l = new QLabel(label, f);
    l->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:8pt; letter-spacing:2px; background:transparent;");
    l->setAlignment(Qt::AlignCenter);

    lay->addWidget(v);
    lay->addWidget(l);
    *valOut = v;
    return f;
}

void setMark(QLabel *l, double sec)
{
    if (sec > 0) {
        l->setText(QString("%1 s").arg(sec, 0, 'f', 2));
        l->setStyleSheet(
            "color:#eef2f6;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:22pt; font-weight:600; background:transparent;");
    } else {
        l->setText(QString(QChar(0x2014)));
        l->setStyleSheet(
            "color:#5e7689;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:22pt; font-weight:600; background:transparent;");
    }
}

} // namespace

AccelPage::AccelPage(QWidget *parent) : QWidget(parent)
{
    setStyleSheet("AccelPage { background-color: #070a0e; }");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(14);

    // ── Top row: timer card + speed gauge card ──
    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(14);

    // Timer card
    auto *timerCard = makeGlassCard();
    auto *tcLay = new QVBoxLayout(timerCard);
    tcLay->setContentsMargins(0, 0, 0, 0);
    tcLay->setSpacing(0);

    auto *tcHead = new QHBoxLayout();
    tcHead->setContentsMargins(22, 18, 22, 14);
    auto *tcTitle = new QLabel(tr("Тест 0-100"), timerCard);
    tcTitle->setStyleSheet("color:#d8e0e7; font-size:13pt; font-weight:600; background:transparent;");
    m_status = new QLabel("READY", timerCard);
    m_status->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:9pt; letter-spacing:3px; background:transparent;");
    tcHead->addWidget(tcTitle);
    tcHead->addStretch();
    tcHead->addWidget(m_status);
    tcLay->addLayout(tcHead);

    m_timerLbl = new QLabel("00:00.0", timerCard);
    m_timerLbl->setAlignment(Qt::AlignCenter);
    QFont tf("JetBrains Mono", 64, QFont::DemiBold);
    m_timerLbl->setFont(tf);
    m_timerLbl->setStyleSheet(
        "color:#eef2f6; background:transparent;"
        " padding:18px 0 6px 0;");
    tcLay->addWidget(m_timerLbl);

    // Progress bar
    auto *progWrap = new QFrame(timerCard);
    progWrap->setFixedHeight(6);
    progWrap->setStyleSheet(
        "QFrame { background:rgba(125,154,179,0.12); border-radius:3px; }");
    auto *pwLay = new QHBoxLayout(progWrap);
    pwLay->setContentsMargins(0, 0, 0, 0);
    pwLay->setSpacing(0);
    m_progressFill = new QFrame(progWrap);
    m_progressFill->setStyleSheet(
        "QFrame { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        " stop:0 #4a90ff, stop:1 #6cb6ff); border-radius:3px; }");
    m_progressFill->setFixedWidth(0);
    pwLay->addWidget(m_progressFill);
    pwLay->addStretch();

    auto *progRow = new QHBoxLayout();
    progRow->setContentsMargins(32, 0, 32, 18);
    progRow->addWidget(progWrap);
    tcLay->addLayout(progRow);

    // Marks row
    auto *marksRow = new QHBoxLayout();
    marksRow->setContentsMargins(24, 0, 24, 22);
    marksRow->setSpacing(0);
    marksRow->addWidget(makeMark("0-60",  &m_mark60),  1);
    marksRow->addWidget(makeMark("0-100", &m_mark100), 1);
    marksRow->addWidget(makeMark("0-160", &m_mark160), 1);
    tcLay->addLayout(marksRow);

    // Action buttons
    auto *btnRow = new QHBoxLayout();
    btnRow->setContentsMargins(22, 18, 22, 22);
    btnRow->setSpacing(10);
    btnRow->addStretch();
    m_startBtn = new QPushButton(QString::fromUtf8("\xe2\x96\xb6  ") + tr("Старт"), timerCard);
    m_startBtn->setMinimumHeight(36);
    m_startBtn->setCursor(Qt::PointingHandCursor);
    m_startBtn->setStyleSheet(
        "QPushButton {"
        " background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "  stop:0 rgba(108,182,255,0.20), stop:1 rgba(108,182,255,0.10));"
        " color:#6cb6ff; border:1px solid rgba(108,182,255,0.40);"
        " border-radius:8px; padding:0 18px; font-size:10pt; font-weight:600; }"
        "QPushButton:hover { background:rgba(108,182,255,0.25); }");
    m_stopBtn = new QPushButton(QString::fromUtf8("\xe2\x96\xa0  ") + tr("Стоп"), timerCard);
    m_stopBtn->setMinimumHeight(36);
    m_stopBtn->setCursor(Qt::PointingHandCursor);
    m_stopBtn->setStyleSheet(
        "QPushButton {"
        " background:rgba(255,107,122,0.08); color:#ff6b7a;"
        " border:1px solid rgba(255,107,122,0.30); border-radius:8px;"
        " padding:0 18px; font-size:10pt; font-weight:600; }"
        "QPushButton:hover { background:rgba(255,107,122,0.18); }");
    m_stopBtn->setVisible(false);
    m_resetBtn = new QPushButton(QString::fromUtf8("\xe2\x9f\xb3  ") + tr("Очистити"), timerCard);
    m_resetBtn->setMinimumHeight(36);
    m_resetBtn->setCursor(Qt::PointingHandCursor);
    btnRow->addWidget(m_startBtn);
    btnRow->addWidget(m_stopBtn);
    btnRow->addWidget(m_resetBtn);
    tcLay->addLayout(btnRow);

    topRow->addWidget(timerCard, 14);

    // Speed gauge card
    auto *gaugeCard = makeGlassCard();
    auto *gcLay = new QVBoxLayout(gaugeCard);
    gcLay->setContentsMargins(0, 0, 0, 0);
    auto *gcHead = new QHBoxLayout();
    gcHead->setContentsMargins(22, 18, 22, 14);
    auto *gcTitle = new QLabel(tr("Live швидкість"), gaugeCard);
    gcTitle->setStyleSheet("color:#d8e0e7; font-size:13pt; font-weight:600; background:transparent;");
    auto *gcUnit = new QLabel("KM/H", gaugeCard);
    gcUnit->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:9pt; letter-spacing:3px; background:transparent;");
    gcHead->addWidget(gcTitle);
    gcHead->addStretch();
    gcHead->addWidget(gcUnit);
    gcLay->addLayout(gcHead);

    m_speedGauge = new ArcGauge("Speed", "km/h", 0, 200, {
        {  0,  60, QColor(110, 231, 183) },
        { 60, 100, QColor(108, 182, 255) },
        {100, 160, QColor(251, 191,  36) },
        {160, 200, QColor(255, 107, 122) },
    }, -1.0, gaugeCard);

    auto *gWrap = new QFrame(gaugeCard);
    gWrap->setStyleSheet("QFrame { background:transparent; }");
    auto *gwLay = new QVBoxLayout(gWrap);
    gwLay->setContentsMargins(24, 8, 24, 24);
    gwLay->addWidget(m_speedGauge);
    gcLay->addWidget(gWrap, 1);

    topRow->addWidget(gaugeCard, 10);
    root->addLayout(topRow);

    // ── CSV analysis card ──
    auto *csvCard = makeGlassCard();
    auto *csvLay = new QVBoxLayout(csvCard);
    csvLay->setContentsMargins(22, 18, 22, 18);
    csvLay->setSpacing(10);

    auto *csvTitle = new QLabel(tr("Аналіз за завантаженим CSV-логом"), csvCard);
    csvTitle->setStyleSheet("color:#d8e0e7; font-size:11pt; font-weight:600; background:transparent;");

    auto *csvDesc = new QLabel(
        tr("Якщо завантажено CSV-лог з колонкою швидкості, натисніть кнопку "
           "для автоматичного обчислення часу розгону."), csvCard);
    csvDesc->setStyleSheet("color:#8ea3b6; font-size:9pt; background:transparent;");
    csvDesc->setWordWrap(true);

    auto *csvRow = new QHBoxLayout();
    auto *csvBtn = new QPushButton(tr("Обчислити з CSV"), csvCard);
    csvBtn->setMinimumHeight(32);
    csvBtn->setCursor(Qt::PointingHandCursor);
    csvBtn->setStyleSheet(
        "QPushButton { background:rgba(125,154,179,0.08); color:#d8e0e7;"
        " border:1px solid rgba(216,224,231,0.10); border-radius:6px;"
        " padding:0 18px; font-size:10pt; }"
        "QPushButton:hover { background:rgba(125,154,179,0.18); color:#eef2f6;"
        " border-color:rgba(108,182,255,0.30); }");
    csvBtn->setFixedWidth(180);
    m_csvResult = new QLabel(QString(QChar(0x2014)), csvCard);
    m_csvResult->setStyleSheet(
        "color:#6cb6ff;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:14pt; font-weight:600; background:transparent;");
    csvRow->addWidget(csvBtn);
    csvRow->addSpacing(20);
    csvRow->addWidget(m_csvResult);
    csvRow->addStretch();

    csvLay->addWidget(csvTitle);
    csvLay->addWidget(csvDesc);
    csvLay->addLayout(csvRow);

    root->addWidget(csvCard);

    // ── History table ──
    auto *histCard = makeGlassCard();
    auto *hcLay = new QVBoxLayout(histCard);
    hcLay->setContentsMargins(0, 0, 0, 0);
    auto *hcHead = new QHBoxLayout();
    hcHead->setContentsMargins(22, 18, 22, 14);
    auto *hcTitle = new QLabel(tr("Історія тестів"), histCard);
    hcTitle->setStyleSheet("color:#d8e0e7; font-size:11pt; font-weight:600; background:transparent;");
    hcHead->addWidget(hcTitle);
    hcHead->addStretch();
    hcLay->addLayout(hcHead);

    m_history = new QTableWidget(histCard);
    m_history->setColumnCount(5);
    m_history->setHorizontalHeaderLabels({tr("Час"), tr("0-60"), tr("0-100"), tr("¼ милі"), tr("Результат")});
    m_history->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_history->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_history->verticalHeader()->setVisible(false);
    m_history->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_history->setAlternatingRowColors(true);
    hcLay->addWidget(m_history);

    root->addWidget(histCard, 1);

    // ── Timer / Connections ──
    m_timer = new QTimer(this);
    m_timer->setInterval(33);
    connect(m_timer,    &QTimer::timeout, this, &AccelPage::onTick);
    connect(m_startBtn, &QPushButton::clicked, this, &AccelPage::start);
    connect(m_stopBtn,  &QPushButton::clicked, this, &AccelPage::stop);
    connect(m_resetBtn, &QPushButton::clicked, this, &AccelPage::resetRun);
    connect(csvBtn,     &QPushButton::clicked, this, &AccelPage::requestCsvCompute);
}

void AccelPage::start()
{
    resetRun();
    m_running = true;
    m_elapsed.start();
    m_timer->start();
    m_startBtn->setVisible(false);
    m_stopBtn->setVisible(true);
    m_status->setText("RUNNING");
    m_status->setStyleSheet(
        "color:#6ee7b7;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:9pt; letter-spacing:3px; background:transparent;");
}

void AccelPage::stop()
{
    m_running = false;
    m_timer->stop();
    m_startBtn->setVisible(true);
    m_stopBtn->setVisible(false);
    m_status->setText("READY");
    m_status->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:9pt; letter-spacing:3px; background:transparent;");
}

void AccelPage::resetRun()
{
    stop();
    m_timerLbl->setText("00:00.0");
    m_progressFill->setFixedWidth(0);
    setMark(m_mark60,  0);
    setMark(m_mark100, 0);
    setMark(m_mark160, 0);
}

void AccelPage::onTick()
{
    if (!m_running) return;
    qint64 ms = m_elapsed.elapsed();
    int s = static_cast<int>(ms / 1000);
    int ds = static_cast<int>((ms % 1000) / 100);
    m_timerLbl->setText(QString("%1:%2.%3")
        .arg(s / 60, 2, 10, QChar('0'))
        .arg(s % 60, 2, 10, QChar('0'))
        .arg(ds));

    // Progress to 100 km/h
    double pct = std::min(100.0, m_lastSpeed);
    int totalBar = 600;
    m_progressFill->setFixedWidth(static_cast<int>(totalBar * pct / 100.0));

    m_speedGauge->setValue(m_lastSpeed);
}

void AccelPage::onPidUpdated(uint8_t pid, double value)
{
    if (pid != 0x0D) return;   // Vehicle Speed
    m_lastSpeed = value;
    m_speedGauge->setValue(value);

    if (!m_running) return;
    double sec = m_elapsed.elapsed() / 1000.0;
    if (value >= 60  && m_mark60->text() == QString(QChar(0x2014)))  setMark(m_mark60,  sec);
    if (value >= 100 && m_mark100->text() == QString(QChar(0x2014))) {
        setMark(m_mark100, sec);
        // Auto-stop and save to history
        int row = m_history->rowCount();
        m_history->insertRow(row);
        m_history->setItem(row, 0, new QTableWidgetItem(QDateTime::currentDateTime().toString("dd.MM hh:mm")));
        m_history->setItem(row, 1, new QTableWidgetItem(m_mark60->text()));
        m_history->setItem(row, 2, new QTableWidgetItem(m_mark100->text()));
        m_history->setItem(row, 3, new QTableWidgetItem(QString(QChar(0x2014))));
        m_history->setItem(row, 4, new QTableWidgetItem("OK"));
        stop();
    }
    if (value >= 160 && m_mark160->text() == QString(QChar(0x2014))) setMark(m_mark160, sec);
}

void AccelPage::onConnected()
{
    m_status->setText("READY");
    m_speedGauge->setInactive();
}

void AccelPage::onDisconnected()
{
    m_lastSpeed = 0;
    if (m_running) stop();
    m_speedGauge->setInactive();
}

void AccelPage::onCsvComputeResult(double seconds)
{
    if (seconds > 0)
        m_csvResult->setText(QString("%1 s").arg(seconds, 0, 'f', 2));
    else
        m_csvResult->setText(tr("Не виявлено розгону 0-100"));
}
