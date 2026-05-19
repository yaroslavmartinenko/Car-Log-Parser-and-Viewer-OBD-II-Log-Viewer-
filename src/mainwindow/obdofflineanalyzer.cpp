#include "obdofflineanalyzer.h"
#include "ui_obdofflineanalyzer.h"
#include "obdpids.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QHeaderView>
#include <QFrame>
#include <QFont>
#include <QTabWidget>
#include <QDateTime>
#include <QTimer>
#include <QFile>
#include <QTextStream>
#include <limits>

// ══════════════════════════════════════════════════
// ObdChartView
// ══════════════════════════════════════════════════
ObdChartView::ObdChartView(QChart *chart, QWidget *parent)
    : QChartView(chart, parent), m_panning(false)
{
    setRenderHint(QPainter::Antialiasing);
    setRubberBand(QChartView::NoRubberBand);
}

void ObdChartView::wheelEvent(QWheelEvent *event)
{
    const double factor = 1.15;
    chart()->zoom(event->angleDelta().y() > 0 ? factor : 1.0 / factor);
    QChartView::wheelEvent(event);
}

void ObdChartView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_panning = true;
        m_lastPos = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QChartView::mousePressEvent(event);
}

void ObdChartView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning) {
        const QPoint delta = event->pos() - m_lastPos;
        m_lastPos = event->pos();
        chart()->scroll(-delta.x(), delta.y());
        event->accept();
        return;
    }
    QChartView::mouseMoveEvent(event);
}

void ObdChartView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_panning) {
        m_panning = false;
        unsetCursor();
        event->accept();
        return;
    }
    QChartView::mouseReleaseEvent(event);
}

// ══════════════════════════════════════════════════
// ObdOfflineAnalyzer
// ══════════════════════════════════════════════════
ObdOfflineAnalyzer::ObdOfflineAnalyzer(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::ObdOfflineAnalyzer)
{
    ui->setupUi(this);
    setupUiCustom();
    m_dtcDb.loadBuiltin();
    updateDtcTable(QString());
    resize(1280, 720);
    setMinimumSize(1000, 600);
}

ObdOfflineAnalyzer::~ObdOfflineAnalyzer()
{
    if (m_obdThread) {
        m_obdThread->quit();
        m_obdThread->wait();
    }
    delete ui;
}

// ──────────────────────────────────────────────────
// setupUiCustom  — головна оболонка
// ──────────────────────────────────────────────────
void ObdOfflineAnalyzer::setupUiCustom()
{
    setWindowTitle(tr("OBD Offline Analyzer — Аналіз діагностичних даних ТЗ"));

    setStyleSheet(R"(
QMainWindow, QWidget { background-color: #070a0e; font-family: 'Segoe UI'; }
QPushButton {
    background: rgba(125,154,179,0.08); color: #d8e0e7;
    border: 1px solid rgba(216,224,231,0.10); border-radius: 6px;
    padding: 5px 14px; min-height: 28px;
}
QPushButton:hover { background: rgba(125,154,179,0.14); border-color: rgba(108,182,255,0.35); color: #eef2f6; }
QPushButton:pressed { background: rgba(108,182,255,0.12); }
QPushButton:disabled { background: rgba(125,154,179,0.04); color: #2a3c50; border-color: rgba(216,224,231,0.05); }
QListWidget {
    background: #0d131b; border: 1px solid rgba(216,224,231,0.07);
    border-radius: 6px; outline: none;
}
QListWidget::item { padding: 4px 8px; border-radius: 4px; margin: 1px 2px; }
QListWidget::item:hover { background: rgba(125,154,179,0.08); }
QListWidget::item:selected { background: rgba(108,182,255,0.12); color: #6cb6ff; }
QTableWidget {
    background: #0d131b; alternate-background-color: rgba(125,154,179,0.03);
    border: 1px solid rgba(216,224,231,0.07); border-radius: 6px;
    gridline-color: rgba(216,224,231,0.05); outline: none;
}
QTableWidget::item { padding: 3px 6px; }
QTableWidget::item:hover { background: rgba(125,154,179,0.07); }
QTableWidget::item:selected { background: rgba(108,182,255,0.12); color: #6cb6ff; }
QHeaderView { background: #0a0e14; }
QHeaderView::section {
    background: #0a0e14; color: #7d9ab3;
    padding: 5px 8px; border: none;
    border-right: 1px solid rgba(216,224,231,0.06);
    border-bottom: 1px solid rgba(216,224,231,0.06);
    font-weight: 600;
}
QLineEdit {
    background: #0d131b; border: 1px solid rgba(216,224,231,0.10);
    border-radius: 6px; padding: 4px 8px; color: #d8e0e7;
    selection-background-color: rgba(108,182,255,0.15); selection-color: #6cb6ff;
    min-height: 26px;
}
QLineEdit:focus { border-color: rgba(108,182,255,0.4); }
QTabWidget::pane { border: 1px solid rgba(216,224,231,0.07); background: #0d131b; top:-1px; border-radius:6px; }
QTabBar::tab {
    background: #0a0e14; color: #5e7689;
    padding: 6px 16px; border-top-left-radius: 6px;
    border-top-right-radius: 6px; margin-right: 3px;
}
QTabBar::tab:selected { background: rgba(108,182,255,0.10); color: #6cb6ff; font-weight: bold; }
QTabBar::tab:hover:!selected { background: rgba(125,154,179,0.07); color: #a4b5c4; }
QCheckBox { color: #d8e0e7; spacing: 6px; }
QCheckBox::indicator {
    width: 16px; height: 16px; border: 2px solid rgba(216,224,231,0.15);
    border-radius: 4px; background: #0d131b;
}
QCheckBox::indicator:checked { background: #6cb6ff; border-color: #6cb6ff; }
QComboBox {
    background: #0d131b; color: #d8e0e7;
    border: 1px solid rgba(216,224,231,0.10); border-radius: 6px;
    padding: 4px 8px; min-height: 26px;
}
QComboBox::drop-down { border: none; width: 20px; }
QComboBox QAbstractItemView {
    background: #0d131b; color: #d8e0e7;
    selection-background-color: rgba(108,182,255,0.12); selection-color: #6cb6ff;
    border: 1px solid rgba(216,224,231,0.10);
}
QScrollBar:vertical { background: #0a0e14; width: 6px; border-radius: 3px; margin: 0; }
QScrollBar::handle:vertical { background: rgba(125,154,179,0.25); border-radius: 3px; min-height: 24px; }
QScrollBar::handle:vertical:hover { background: rgba(125,154,179,0.45); }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: #0a0e14; height: 6px; border-radius: 3px; margin: 0; }
QScrollBar::handle:horizontal { background: rgba(125,154,179,0.25); border-radius: 3px; min-width: 24px; }
QScrollBar::handle:horizontal:hover { background: rgba(125,154,179,0.45); }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QStatusBar { background: #0a0e14; color: #5e7689; border-top: 1px solid rgba(216,224,231,0.06); }
QToolTip {
    background: #121922; color: #d8e0e7;
    border: 1px solid rgba(108,182,255,0.30); border-radius: 6px; padding: 4px 8px;
}
QFrame#vSep { background: rgba(216,224,231,0.08); max-width: 1px; border: none; }
)");

    // ── Кореневий контейнер: sidebar | (header + stack) ──
    auto *root    = new QWidget(this);
    auto *rootLay = new QHBoxLayout(root);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    m_sidebar = buildSidebar();
    rootLay->addWidget(m_sidebar);

    auto *rightSide = new QWidget(root);
    auto *rightLay  = new QVBoxLayout(rightSide);
    rightLay->setContentsMargins(0, 0, 0, 0);
    rightLay->setSpacing(0);

    rightLay->addWidget(buildHeader());

    m_stack = new QStackedWidget(rightSide);
    rightLay->addWidget(m_stack, 1);

    rootLay->addWidget(rightSide, 1);
    setCentralWidget(root);

    // ── Сторінки ──
    m_homeScreen = new HomeScreen(root);
    m_stack->addWidget(m_homeScreen);       // 0

    m_stack->addWidget(buildAnalysisPage()); // 1

    m_sensorPage = new SensorPage(root);
    m_stack->addWidget(m_sensorPage);       // 2

    m_dashPage = new DashboardPage(root);
    m_stack->addWidget(m_dashPage);         // 3

    m_stack->addWidget(buildDtcPage());     // 4
    m_stack->addWidget(buildAccelPage());   // 5

    m_fuelStatsPage = new FuelStatsPage(root);
    m_stack->addWidget(m_fuelStatsPage);    // 6

    // ── OBD ──
    m_obdThread = new QThread(this);
    m_obdConn = new ObdConnection();
    m_obdConn->moveToThread(m_obdThread);
    connect(m_obdThread, &QThread::finished, m_obdConn, &QObject::deleteLater);
    m_obdThread->start();

    // ── Коннекти навігації ──
    connect(m_homeScreen, &HomeScreen::tileClicked,
            this, &ObdOfflineAnalyzer::navigateTo);

    // ── Wire HomeScreen quick-stats to OBD ──
    connect(m_obdConn, &ObdConnection::pidValueUpdated,
            this, [this](uint8_t pid, double v, qint64) {
                m_homeScreen->onPidUpdated(pid, v);
            });
    connect(m_obdConn, &ObdConnection::connected, this, [this]() {
        m_homeScreen->onConnected(m_obdConn->portName());
    });
    connect(m_obdConn, &ObdConnection::disconnected,
            m_homeScreen, &HomeScreen::onDisconnected);
    connect(m_obdConn, &ObdConnection::dtcCodesReceived,
            this, [this](const QStringList &codes, bool /*pending*/) {
                m_homeScreen->onDtcCountChanged(codes.size(), 0);
            });

    // ── Коннекти OBD ──
    connect(m_obdConn, &ObdConnection::connected,
            this, &ObdOfflineAnalyzer::onObdConnected);
    connect(m_obdConn, &ObdConnection::disconnected,
            this, &ObdOfflineAnalyzer::onObdDisconnected);
    connect(m_obdConn, &ObdConnection::pidValueUpdated,
            this, &ObdOfflineAnalyzer::onObdPidUpdated);
    connect(m_obdConn, &ObdConnection::errorOccurred,
            this, &ObdOfflineAnalyzer::onObdError);
    connect(m_obdConn, &ObdConnection::dtcCodesReceived,
            this, &ObdOfflineAnalyzer::onDtcCodesReceived);
    connect(m_obdConn, &ObdConnection::dtcsCleared,
            this, &ObdOfflineAnalyzer::onDtcsCleared);
    connect(m_obdConn, &ObdConnection::pidValueUpdated,
            m_fuelStatsPage, &FuelStatsPage::onPidUpdated);
    connect(m_obdConn, &ObdConnection::connected,
            m_fuelStatsPage, &FuelStatsPage::onConnected);
    connect(m_obdConn, &ObdConnection::disconnected,
            m_fuelStatsPage, &FuelStatsPage::onDisconnected);

    // ── Record timer: snapshot current sample every 200 ms while recording ──
    m_recordTimer = new QTimer(this);
    m_recordTimer->setInterval(200);
    connect(m_recordTimer, &QTimer::timeout, this, [this] {
        if (!m_recording) return;
        const double secs =
            (QDateTime::currentMSecsSinceEpoch() - m_recordStartMs) / 1000.0;
        m_recordTimes.append(secs);
        const QVector<uint8_t> recPids =
            {0x0C, 0x0D, 0x05, 0x04, 0x0F, 0x11, 0x2F, 0x0B, 0x10, 0x5E, 0x33};
        for (uint8_t p : recPids)
            m_recordedData[p].append(m_currentSample.value(p, 0.0));
        const int totalSecs = static_cast<int>(secs);
        if (m_recordStatusLbl)
            m_recordStatusLbl->setText(
                tr("\xe2\x97\x8f %1:%2  %3 рядків")
                    .arg(totalSecs / 60, 2, 10, QChar('0'))
                    .arg(totalSecs % 60, 2, 10, QChar('0'))
                    .arg(m_recordTimes.size()));
    });

    navigateTo(0);
}

// ──────────────────────────────────────────────────
// buildSidebar  — 220 px full sidebar
// ──────────────────────────────────────────────────
QWidget *ObdOfflineAnalyzer::buildSidebar()
{
    auto *bar = new QWidget(this);
    bar->setFixedWidth(220);
    bar->setObjectName("sidebar");
    bar->setStyleSheet(
        "QWidget#sidebar {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(13,19,27,0.96), stop:1 rgba(7,10,14,0.97));"
        " border-right: 1px solid rgba(216,224,231,0.06); }");

    auto *lay = new QVBoxLayout(bar);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    // ── Brand ──
    auto *brand = new QWidget(bar);
    brand->setObjectName("sidebarBrand");
    brand->setStyleSheet(
        "QWidget#sidebarBrand { background:transparent;"
        " border-bottom:1px solid rgba(216,224,231,0.06); }");
    brand->setFixedHeight(64);

    auto *brandLay = new QHBoxLayout(brand);
    brandLay->setContentsMargins(14, 8, 14, 8);
    brandLay->setSpacing(12);

    // Brand mark — small blue square
    auto *brandMark = new QLabel("O", brand);
    brandMark->setFixedSize(36, 36);
    brandMark->setAlignment(Qt::AlignCenter);
    brandMark->setFont(QFont("Segoe UI", 12, QFont::Bold));
    brandMark->setStyleSheet(
        "QLabel {"
        " background: qlineargradient(x1:0.3, y1:0, x2:1, y2:1,"
        "  stop:0 #2d6fd4, stop:1 #1a3d7a);"
        " border: 1px solid rgba(108,182,255,0.5);"
        " border-radius: 10px; color: rgba(255,255,255,0.9); }");

    auto *brandText = new QWidget(brand);
    auto *brandTextLay = new QVBoxLayout(brandText);
    brandTextLay->setContentsMargins(0, 0, 0, 0);
    brandTextLay->setSpacing(4);

    auto *brandName = new QLabel("OBD Analyzer", brand);
    brandName->setStyleSheet(
        "color:#eef2f6; font-size:13px; font-weight:700;"
        " letter-spacing:-0.01em; background:transparent;");

    auto *brandSub = new QLabel("OFFLINE \xc2\xb7 V2.0", brand);
    brandSub->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:9px; letter-spacing:3px; background:transparent;");

    brandTextLay->addWidget(brandName);
    brandTextLay->addWidget(brandSub);
    brandLay->addWidget(brandMark);
    brandLay->addWidget(brandText, 1);
    lay->addWidget(brand);

    // ── Nav area ──
    auto *navArea = new QWidget(bar);
    navArea->setStyleSheet("background:transparent;");
    auto *navLay  = new QVBoxLayout(navArea);
    navLay->setContentsMargins(10, 16, 10, 10);
    navLay->setSpacing(2);

    auto addSection = [&](const char *title) {
        auto *lbl = new QLabel(title, navArea);
        lbl->setStyleSheet(
            "color:#5e7689;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:8px; letter-spacing:4px;"
            " padding:12px 8px 5px 8px; background:transparent;");
        navLay->addWidget(lbl);
    };

    struct NavDef { const char *icon; const char *label; };
    const NavDef navs[7] = {
        { "\xe2\x8c\x82", "Головна"   },  // ⌂  page 0
        { "\xe2\x8f\xba", "Аналіз"    },  // ⏺  page 1
        { "\xe2\x98\xb0", "Датчики"   },  // ☰  page 2
        { "\xe2\x97\x89", "Наживо"    },  // ◉  page 3
        { "\xe2\x9a\xa0", "DTC"       },  // ⚠  page 4
        { "\xe2\x86\x97", "Тест"      },  // ↗  page 5
        { "\xe2\x9b\xbd", "Паливо"    },  // ⛽ page 6
    };

    addSection("\xd0\x9d\xd0\x90\xd0\x92\xd0\x86\xd0\x93\xd0\x90\xd0\xa6\xd0\x86\xd0\xaf");  // НАВІГАЦІЯ
    for (int i = 0; i < 3; ++i) {
        auto *item = new SideNavItem(
            QString::fromUtf8(navs[i].icon),
            QString::fromUtf8(navs[i].label), navArea);
        item->onClick = [this, idx = i] { navigateTo(idx); };
        m_navBtns[i] = item;
        navLay->addWidget(item);
    }

    addSection("\xd0\x9c\xd0\x9e\xd0\x9d\xd0\x86\xd0\xa2\xd0\x9e\xd0\xa0\xd0\x86\xd0\x9d\xd0\x93");  // МОНІТОРИНГ
    for (int i = 3; i < 7; ++i) {
        auto *item = new SideNavItem(
            QString::fromUtf8(navs[i].icon),
            QString::fromUtf8(navs[i].label), navArea);
        item->onClick = [this, idx = i] { navigateTo(idx); };
        m_navBtns[i] = item;
        navLay->addWidget(item);
    }

    navLay->addStretch();
    lay->addWidget(navArea, 1);

    // ── Connection panel (bottom) ──
    auto *conn = new QWidget(bar);
    conn->setObjectName("connPanel");
    conn->setStyleSheet(
        "QWidget#connPanel {"
        " background: rgba(125,154,179,0.04);"
        " border: 1px solid rgba(216,224,231,0.06);"
        " border-radius: 14px; margin: 0 10px 12px 10px; }");

    auto *connLay = new QVBoxLayout(conn);
    connLay->setContentsMargins(14, 12, 14, 12);
    connLay->setSpacing(8);

    // Title row
    auto *connTitleRow = new QHBoxLayout();
    auto *connTitle = new QLabel("\xd0\x9f\xd0\x86\xd0\x94\xd0\x9a\xd0\x9b\xd0\xae\xd0\xa7\xd0\x95\xd0\x9d\xd0\x9d\xd0\xaf", conn);  // ПІДКЛЮЧЕННЯ
    connTitle->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:8px; letter-spacing:3px; background:transparent;");

    m_connStatusTxt = new QLabel(tr("Offline"), conn);
    m_connStatusTxt->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:8px; letter-spacing:2px; background:transparent;");

    m_statusDot = new QLabel(conn);
    m_statusDot->setFixedSize(8, 8);
    m_statusDot->setStyleSheet("background:#2a3d55; border-radius:4px;");

    connTitleRow->addWidget(connTitle);
    connTitleRow->addStretch();
    connTitleRow->addWidget(m_statusDot);
    connTitleRow->addWidget(m_connStatusTxt);
    connLay->addLayout(connTitleRow);

    // Port row: combo + refresh
    auto *portRow = new QHBoxLayout();
    m_portCombo = new QComboBox(conn);
    m_portCombo->addItems(ObdConnection::availablePorts());
    m_portCombo->setToolTip(tr("COM-порт ELM327"));
    m_portCombo->setStyleSheet(
        "QComboBox { background:#0d1520; color:#d8e0e7;"
        " border:1px solid rgba(216,224,231,0.10); border-radius:6px;"
        " padding:4px 6px; font-size:9pt; min-height:26px; }"
        "QComboBox::drop-down { border:none; width:16px; }"
        "QComboBox QAbstractItemView { background:#0d1520; color:#d8e0e7;"
        " selection-background-color:#162030; border:1px solid #2a3d55; }");

    m_refreshPorts = new QPushButton("\xe2\x9f\xb3", conn);  // ⟳
    m_refreshPorts->setFixedSize(28, 28);
    m_refreshPorts->setToolTip(tr("Оновити порти"));
    m_refreshPorts->setStyleSheet(
        "QPushButton { font-size:11pt; background:rgba(125,154,179,0.08);"
        " border:1px solid rgba(216,224,231,0.08); border-radius:6px;"
        " color:#7d9ab3; padding:0; }"
        "QPushButton:hover { border-color:rgba(108,182,255,0.4); color:#6cb6ff; }");

    portRow->addWidget(m_portCombo, 1);
    portRow->addWidget(m_refreshPorts);
    connLay->addLayout(portRow);

    // Connect button
    m_connectBtn = new QPushButton(tr("\xe2\x97\x8b  \xd0\x9f\xd1\x96\xd0\xb4\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87\xd0\xb8\xd1\x82\xd0\xb8"), conn);  // ○ Підключити
    m_connectBtn->setMinimumHeight(36);
    m_connectBtn->setStyleSheet(
        "QPushButton {"
        " background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "  stop:0 #6cb6ff, stop:1 #4a90ff);"
        " color: #070a0e; border: 1px solid #6cb6ff; border-radius: 8px;"
        " font-weight: 700; font-size: 9pt; letter-spacing: 1px;"
        " padding: 0 12px;"
        " box-shadow: 0 4px 12px rgba(45,111,212,0.4);"
        "}"
        "QPushButton:hover {"
        " background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "  stop:0 #80c4ff, stop:1 #5fa0ff); }"
        "QPushButton:pressed { padding-top:1px; }"
        "QPushButton:disabled { background:#0f1825; color:#2a3c50; border-color:#1a2838; }");

    connLay->addWidget(m_connectBtn);
    lay->addWidget(conn);

    connect(m_connectBtn,   &QPushButton::clicked, this, &ObdOfflineAnalyzer::onConnectClicked);
    connect(m_refreshPorts, &QPushButton::clicked, this, &ObdOfflineAnalyzer::onRefreshPorts);

    return bar;
}

// ──────────────────────────────────────────────────
// buildHeader  — simplified: toggle + title + breadcrumb
// ──────────────────────────────────────────────────
QWidget *ObdOfflineAnalyzer::buildHeader()
{
    auto *hdr = new QWidget(this);
    hdr->setFixedHeight(54);
    hdr->setObjectName("headerBar");
    hdr->setStyleSheet(
        "#headerBar {"
        " background: rgba(7,10,14,0.94);"
        " border-bottom: 1px solid rgba(216,224,231,0.06); }");

    auto *lay = new QHBoxLayout(hdr);
    lay->setContentsMargins(14, 0, 18, 0);
    lay->setSpacing(10);

    // Sidebar toggle
    m_toggleSidebarBtn = new QPushButton("\xe2\x98\xb0", hdr);  // ☰
    m_toggleSidebarBtn->setFixedSize(36, 36);
    m_toggleSidebarBtn->setToolTip(tr("Показати / сховати меню"));
    m_toggleSidebarBtn->setStyleSheet(
        "QPushButton { font-size:13pt; background:transparent; border:none;"
        " color:#5d7a90; padding:0; border-radius:6px; }"
        "QPushButton:hover { color:#d8e0e7; background:rgba(125,154,179,0.10); }");

    // Title + breadcrumb stack
    auto *titleBox = new QWidget(hdr);
    auto *titleLay = new QVBoxLayout(titleBox);
    titleLay->setContentsMargins(0, 0, 0, 0);
    titleLay->setSpacing(1);

    m_pageTitleLbl = new QLabel(tr("OBD Offline Analyzer"), titleBox);
    m_pageTitleLbl->setStyleSheet(
        "color:#eef2f6; font-size:14px; font-weight:700;"
        " letter-spacing:-0.02em; background:transparent;");

    m_breadcrumbLbl = new QLabel("", titleBox);
    m_breadcrumbLbl->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:9px; letter-spacing:2px; background:transparent;");
    m_breadcrumbLbl->hide();

    titleLay->addWidget(m_pageTitleLbl);
    titleLay->addWidget(m_breadcrumbLbl);

    lay->addWidget(m_toggleSidebarBtn);
    lay->addWidget(titleBox);
    lay->addStretch();

    // Back button (minimal, right side)
    m_backButton = new QPushButton(tr("\xe2\x86\x90 \xd0\x93\xd0\xbe\xd0\xbb\xd0\xbe\xd0\xb2\xd0\xbd\xd0\xb0"), hdr);  // ← Головна
    m_backButton->setFixedHeight(30);
    m_backButton->setStyleSheet(
        "QPushButton { background:transparent; color:#5d7a90; border:none;"
        " font-size:9pt; padding:0 8px; border-radius:5px; }"
        "QPushButton:hover { color:#d8e0e7; background:rgba(125,154,179,0.08); }");
    m_backButton->setVisible(false);
    lay->addWidget(m_backButton);

    connect(m_backButton,       &QPushButton::clicked, this, [this] { navigateTo(0); });
    connect(m_toggleSidebarBtn, &QPushButton::clicked, this, [this] {
        if (m_sidebar) m_sidebar->setVisible(!m_sidebar->isVisible());
    });

    return hdr;
}

// ──────────────────────────────────────────────────
// buildAnalysisPage  — сторінка CSV + графік + DTC
// ──────────────────────────────────────────────────
QWidget *ObdOfflineAnalyzer::buildAnalysisPage()
{
    auto *page = new QWidget();
    auto *rootLayout = new QVBoxLayout(page);
    rootLayout->setContentsMargins(5, 5, 5, 5);
    rootLayout->setSpacing(5);

    // ── Верхні кнопки ──
    auto *topButtons = new QHBoxLayout();

    m_openButton      = new QPushButton(tr("Відкрити CSV лог"), page);
    m_resetZoomButton = new QPushButton(tr("Скинути масштаб"), page);
    m_resetZoomButton->setEnabled(false);
    m_normalizeCheck  = new QCheckBox(tr("Нормувати до 0–100%"), page);
    m_openDtcButton   = new QPushButton(tr("Відкрити DTC CSV"), page);
    m_openDtcButton->hide();
    m_openDtcLogButton= new QPushButton(tr("Відкрити журнал DTC"), page);

    topButtons->addWidget(m_openButton);
    topButtons->addWidget(m_resetZoomButton);
    topButtons->addWidget(m_normalizeCheck);

    auto *btnSep = new QFrame(page);
    btnSep->setFrameShape(QFrame::VLine);
    btnSep->setObjectName("vSep");
    topButtons->addWidget(btnSep);

    topButtons->addWidget(m_openDtcLogButton);

    auto *btnSep2 = new QFrame(page);
    btnSep2->setFrameShape(QFrame::VLine);
    btnSep2->setObjectName("vSep");
    topButtons->addWidget(btnSep2);

    m_recordButton = new QPushButton(tr("\xe2\x97\x8f  Записати OBD"), page);
    m_recordButton->setEnabled(false);
    m_recordButton->setToolTip(tr("Підключіться до OBD-адаптера, щоб розпочати запис сигналів у CSV-файл"));
    topButtons->addWidget(m_recordButton);

    m_recordStatusLbl = new QLabel(page);
    m_recordStatusLbl->setStyleSheet(
        "color:#f38ba8; font-family:'Consolas','Courier New',monospace; font-size:8.5pt;");
    m_recordStatusLbl->hide();
    topButtons->addWidget(m_recordStatusLbl);

    topButtons->addStretch();

    m_openButton->setToolTip(tr("Завантажити CSV-файл з логами сенсорів OBD-II"));
    m_resetZoomButton->setToolTip(tr("Скинути масштаб графіка"));
    m_normalizeCheck->setToolTip(tr("Нормувати всі сигнали до 0–100%"));
    m_openDtcLogButton->setToolTip(tr("Завантажити CSV-файл журналу помилок"));

    // ── Панель статистики ──
    auto *infoLayout = new QHBoxLayout();

    m_infoLabel   = new QLabel(tr("Файл логів не завантажено"), page);
    m_cursorLabel = new QLabel(tr("Курсор: —"), page);

    m_infoLabel->setTextFormat(Qt::RichText);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_infoLabel->setStyleSheet(
        "background-color:#111d2d; border:1px solid #1e2d40; border-radius:4px;"
        "padding:6px 10px; font-family:'Consolas','Courier New',monospace; font-size:8.5pt;");

    m_cursorLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    m_cursorLabel->setStyleSheet(
        "background-color:#111d2d; border:1px solid #1e2d40; border-radius:4px;"
        "padding:6px 10px; font-family:'Consolas','Courier New',monospace; font-size:8.5pt;"
        "min-width:360px;");

    infoLayout->addWidget(m_infoLabel, 1);
    infoLayout->addSpacing(10);
    infoLayout->addWidget(m_cursorLabel, 0);

    // ── Основний вміст ──
    auto *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(5);

    // Список сигналів
    auto *signalBox    = new QVBoxLayout();
    auto *signalHeader = new QLabel(tr("Сигнали (мульти-вибір):"), page);
    signalHeader->setStyleSheet("color:#9aafc2; font-weight:bold; padding:2px 0;");
    signalBox->setSpacing(4);
    signalBox->addWidget(signalHeader);

    m_signalList = new QListWidget(page);
    m_signalList->setSelectionMode(QAbstractItemView::MultiSelection);
    m_signalList->setWordWrap(true);
    m_signalList->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_signalList->setFixedWidth(260);
    signalBox->addWidget(m_signalList);

    // Графік
    m_chart = new QChart();
    m_chart->setTitle(tr("Графік OBD-II параметрів"));
    m_chart->setBackgroundBrush(QBrush(QColor(0x0d, 0x0d, 0x1c)));
    m_chart->setPlotAreaBackgroundBrush(QBrush(QColor(0x08, 0x08, 0x14)));
    m_chart->setPlotAreaBackgroundVisible(true);
    m_chart->setDropShadowEnabled(false);
    m_chart->setTitleFont(QFont("Segoe UI", 11, QFont::Bold));
    m_chart->setTitleBrush(QBrush(QColor(0x9A, 0xAF, 0xC2)));
    m_chart->legend()->setBackgroundVisible(true);
    m_chart->legend()->setBrush(QBrush(QColor(0x10, 0x10, 0x22)));
    m_chart->legend()->setPen(QPen(QColor(0x1e, 0x20, 0x40)));
    m_chart->legend()->setLabelBrush(QBrush(QColor(0x88, 0x98, 0xb8)));
    m_chart->legend()->setFont(QFont("Segoe UI", 8));

    m_chartView = new ObdChartView(m_chart, page);
    m_chartView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_chartView->setBackgroundBrush(QBrush(QColor(0x0d, 0x0d, 0x1c)));
    m_chartView->setFrameShape(QFrame::NoFrame);

    // DTC Timeline (журнал помилок з CSV-логу)
    auto *timelineBox    = new QVBoxLayout();
    auto *timelineLabel  = new QLabel(tr("Журнал DTC (з лог-файлу):"), page);
    timelineLabel->setStyleSheet("color:#9aafc2; font-weight:bold; padding:2px 0;");
    timelineBox->setSpacing(4);
    timelineBox->addWidget(timelineLabel);

    m_dtcTimelineTable = new QTableWidget(page);
    m_dtcTimelineTable->setColumnCount(4);
    m_dtcTimelineTable->setHorizontalHeaderLabels(
        {tr("Час (с)"), tr("hh:mm:ss"), tr("Код"), tr("Опис")});
    m_dtcTimelineTable->horizontalHeader()->setStretchLastSection(true);
    m_dtcTimelineTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_dtcTimelineTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_dtcTimelineTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_dtcTimelineTable->setAlternatingRowColors(true);
    m_dtcTimelineTable->verticalHeader()->setVisible(false);
    m_dtcTimelineTable->setFixedWidth(360);
    timelineBox->addWidget(m_dtcTimelineTable);

    contentLayout->addLayout(signalBox);
    contentLayout->addWidget(m_chartView, 1);
    contentLayout->addLayout(timelineBox);

    rootLayout->addLayout(topButtons);
    rootLayout->addLayout(infoLayout);
    rootLayout->addLayout(contentLayout, 1);

    // ── Коннекти сторінки аналізу ──
    connect(m_openButton, &QPushButton::clicked,
            this, &ObdOfflineAnalyzer::onOpenFile);

    connect(m_resetZoomButton, &QPushButton::clicked, this, [this] {
        if (m_chart) m_chart->zoomReset();
    });

    connect(m_signalList, &QListWidget::itemSelectionChanged,
            this, &ObdOfflineAnalyzer::onSelectionChanged);

    connect(m_normalizeCheck, &QCheckBox::toggled,
            this, [this](bool) { updateChart(); });

    connect(m_openDtcButton, &QPushButton::clicked,
            this, &ObdOfflineAnalyzer::onOpenDtcFile);

    connect(m_openDtcLogButton, &QPushButton::clicked,
            this, &ObdOfflineAnalyzer::onOpenDtcLogFile);

    connect(m_recordButton, &QPushButton::clicked,
            this, &ObdOfflineAnalyzer::onRecordToggle);

    connect(m_dtcTimelineTable, &QTableWidget::itemSelectionChanged,
            this, &ObdOfflineAnalyzer::onDtcTimelineSelectionChanged);

    return page;
}

// ──────────────────────────────────────────────────
// buildDtcPage — сканер + довідник DTC
// ──────────────────────────────────────────────────
QWidget *ObdOfflineAnalyzer::buildDtcPage()
{
    auto *page = new QWidget();
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *tabs = new QTabWidget(page);

    // ══════════════════ Вкладка: Сканер OBD ══════════════════
    auto *scanWidget = new QWidget();
    auto *scanRoot   = new QVBoxLayout(scanWidget);
    scanRoot->setContentsMargins(14, 14, 14, 14);
    scanRoot->setSpacing(10);

    // Кнопки дій
    auto *btnRow = new QHBoxLayout();
    m_scanBtn = new QPushButton(tr("⟳  Сканувати (Mode 03)"), scanWidget);
    m_scanBtn->setToolTip(tr("Зчитати поточні збережені коди несправностей"));
    m_scanBtn->setMinimumHeight(34);

    m_pendingBtn = new QPushButton(tr("⟳  Очікуючі (Mode 07)"), scanWidget);
    m_pendingBtn->setToolTip(tr("Зчитати очікуючі (intermittent) коди несправностей"));
    m_pendingBtn->setMinimumHeight(34);

    m_clearDtcBtn = new QPushButton(tr("✕  Очистити помилки"), scanWidget);
    m_clearDtcBtn->setToolTip(tr("Стерти всі збережені коди несправностей (Mode 04)"));
    m_clearDtcBtn->setMinimumHeight(34);
    m_clearDtcBtn->setStyleSheet(
        "QPushButton { background:#f38ba8; color:#1e1e2e; font-weight:bold; }"
        "QPushButton:hover { background:#fab4c1; }"
        "QPushButton:disabled { background:#585b70; color:#6c7086; }");

    btnRow->addWidget(m_scanBtn);
    btnRow->addWidget(m_pendingBtn);
    btnRow->addSpacing(20);
    btnRow->addWidget(m_clearDtcBtn);
    btnRow->addStretch();

    // Статус
    m_scanStatusLabel = new QLabel(tr("● Не підключено до OBD-адаптера"), scanWidget);
    m_scanStatusLabel->setStyleSheet("color:#6c7086; font-size:9pt; padding:2px 0;");

    // Таблиця результатів
    m_scanTable = new QTableWidget(scanWidget);
    m_scanTable->setColumnCount(3);
    m_scanTable->setHorizontalHeaderLabels({tr("Код"), tr("Тип"), tr("Опис")});
    m_scanTable->horizontalHeader()->setStretchLastSection(true);
    m_scanTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_scanTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_scanTable->setAlternatingRowColors(true);
    m_scanTable->verticalHeader()->setVisible(false);
    m_scanTable->setColumnWidth(0, 90);
    m_scanTable->setColumnWidth(1, 120);

    // Попередження про очищення
    auto *warnLabel = new QLabel(
        tr("⚠  Очищення кодів скидає лампу Check Engine та всю збережену діагностику. "
           "Виконуйте лише після усунення несправності."), scanWidget);
    warnLabel->setWordWrap(true);
    warnLabel->setStyleSheet(
        "color:#fab387; font-size:8.5pt; background:#2a1f1a; border:1px solid #5c3a2a;"
        "border-radius:4px; padding:6px 10px;");

    scanRoot->addLayout(btnRow);
    scanRoot->addWidget(m_scanStatusLabel);
    scanRoot->addWidget(m_scanTable, 1);
    scanRoot->addWidget(warnLabel);

    // ══════════════════ Вкладка: Довідник DTC ══════════════════
    auto *refWidget = new QWidget();
    auto *refRoot   = new QVBoxLayout(refWidget);
    refRoot->setContentsMargins(14, 14, 14, 14);
    refRoot->setSpacing(8);

    auto *searchRow   = new QHBoxLayout();
    auto *searchLabel = new QLabel(tr("Пошук:"), refWidget);
    searchLabel->setStyleSheet("color:#b7c6d4;");
    m_dtcSearchEdit = new QLineEdit(refWidget);
    m_dtcSearchEdit->setPlaceholderText(tr("Код або опис... напр. P0300"));
    m_dtcSearchEdit->setFixedHeight(30);
    searchRow->addWidget(searchLabel);
    searchRow->addWidget(m_dtcSearchEdit, 1);

    m_dtcTable = new QTableWidget(refWidget);
    m_dtcTable->setColumnCount(2);
    m_dtcTable->setHorizontalHeaderLabels({tr("Код"), tr("Опис")});
    m_dtcTable->horizontalHeader()->setStretchLastSection(true);
    m_dtcTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_dtcTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_dtcTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_dtcTable->setAlternatingRowColors(true);
    m_dtcTable->verticalHeader()->setVisible(false);
    m_dtcTable->setColumnWidth(0, 100);

    refRoot->addLayout(searchRow);
    refRoot->addWidget(m_dtcTable, 1);

    tabs->addTab(scanWidget, tr("Сканер OBD"));
    tabs->addTab(refWidget,  tr("Довідник DTC"));

    root->addWidget(tabs, 1);

    // ── Коннекти ──
    connect(m_dtcSearchEdit, &QLineEdit::textChanged,
            this, &ObdOfflineAnalyzer::onDtcSearchTextChanged);

    connect(m_scanBtn, &QPushButton::clicked, this, [this] {
        if (!m_obdConn || !m_obdConn->isConnected()) {
            m_scanStatusLabel->setText(tr("● OBD не підключено. Спочатку підключіться."));
            return;
        }
        m_scanTable->setRowCount(0);
        m_scanStatusLabel->setText(tr("↻ Сканування поточних кодів..."));
        m_scanBtn->setEnabled(false);
        m_pendingBtn->setEnabled(false);
        m_obdConn->scanDtcs();
    });

    connect(m_pendingBtn, &QPushButton::clicked, this, [this] {
        if (!m_obdConn || !m_obdConn->isConnected()) {
            m_scanStatusLabel->setText(tr("● OBD не підключено. Спочатку підключіться."));
            return;
        }
        m_scanTable->setRowCount(0);
        m_scanStatusLabel->setText(tr("↻ Сканування очікуючих кодів..."));
        m_scanBtn->setEnabled(false);
        m_pendingBtn->setEnabled(false);
        m_obdConn->scanPendingDtcs();
    });

    connect(m_clearDtcBtn, &QPushButton::clicked, this, [this] {
        if (!m_obdConn || !m_obdConn->isConnected()) {
            m_scanStatusLabel->setText(tr("● OBD не підключено. Спочатку підключіться."));
            return;
        }
        auto btn = QMessageBox::warning(
            this, tr("Очистити коди несправностей"),
            tr("Це видалить ВСІ збережені DTC коди та скине лампу Check Engine.\n\n"
               "Продовжити?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (btn != QMessageBox::Yes) return;
        m_scanStatusLabel->setText(tr("↻ Очищення кодів..."));
        m_clearDtcBtn->setEnabled(false);
        m_obdConn->clearDtcs();
    });

    return page;
}

// ──────────────────────────────────────────────────
// buildAccelPage — тест прискорення 0–100 км/год
// ──────────────────────────────────────────────────
QWidget *ObdOfflineAnalyzer::buildAccelPage()
{
    m_accelPage = new AccelPage(this);

    // Wire CSV compute button: when AccelPage asks for CSV calc, we run it
    connect(m_accelPage, &AccelPage::requestCsvCompute, this, [this] {
        if (m_parser.isEmpty()) {
            m_accelPage->onCsvComputeResult(-1.0);
            return;
        }
        const QVector<double> &time = m_parser.time();
        const auto &sigMap = m_parser.getSignals();
        double result = -1.0;
        for (auto it = sigMap.constBegin(); it != sigMap.constEnd(); ++it) {
            if (it.key().contains("Speed", Qt::CaseInsensitive)) {
                result = computeZeroToHundred(time, it.value());
                if (result > 0.0) break;
            }
        }
        m_accelPage->onCsvComputeResult(result);
    });

    // Forward OBD speed updates
    connect(m_obdConn, &ObdConnection::pidValueUpdated,
            this, [this](uint8_t pid, double v, qint64) {
                if (m_accelPage) m_accelPage->onPidUpdated(pid, v);
            });
    connect(m_obdConn, &ObdConnection::connected,
            m_accelPage, &AccelPage::onConnected);
    connect(m_obdConn, &ObdConnection::disconnected,
            m_accelPage, &AccelPage::onDisconnected);

    return m_accelPage;
}

// ──────────────────────────────────────────────────
// navigateTo
// ──────────────────────────────────────────────────
void ObdOfflineAnalyzer::navigateTo(int pageIdx)
{
    static const QString titles[] = {
        "OBD Offline Analyzer",
        "CSV Аналіз / Графік",
        "Усі датчики",
        "Панель керування",
        "Діагностичні коди DTC",
        "Тест прискорення 0–100",
        "Статистика палива",
    };
    static const QString crumbs[] = {
        "",
        "АНАЛІЗ / CSV",
        "SENSORS / ДАТЧИКИ",
        "SENSORS / LIVE",
        "DIAGNOSTICS / DTC",
        "DIAGNOSTICS / ТЕСТ",
        "DIAGNOSTICS / ПАЛИВО",
    };

    m_stack->setCurrentIndex(pageIdx);

    if (m_backButton)    m_backButton->setVisible(pageIdx != 0);
    if (m_pageTitleLbl && pageIdx >= 0 && pageIdx < 7)
        m_pageTitleLbl->setText(titles[pageIdx]);
    if (m_breadcrumbLbl && pageIdx >= 0 && pageIdx < 7) {
        m_breadcrumbLbl->setText(crumbs[pageIdx]);
        m_breadcrumbLbl->setVisible(!crumbs[pageIdx].isEmpty());
    }

    for (int i = 0; i < 7; ++i) {
        if (m_navBtns[i]) m_navBtns[i]->setActive(i == pageIdx);
    }
}

// ══════════════════════════════════════════════════
// OBD слоти
// ══════════════════════════════════════════════════
void ObdOfflineAnalyzer::onConnectClicked()
{
    if (m_obdConn->isConnected()) {
        QMetaObject::invokeMethod(m_obdConn, "disconnectFromAdapter", Qt::QueuedConnection);
    } else {
        const QString port = m_portCombo->currentText();
        QMetaObject::invokeMethod(m_obdConn, [this, port]() {
            m_obdConn->setPort(port);
            m_obdConn->connectToAdapter();
        }, Qt::QueuedConnection);
        m_connectBtn->setText(tr("Підключення..."));
        m_connectBtn->setEnabled(false);
    }
}

void ObdOfflineAnalyzer::onRefreshPorts()
{
    const QString cur = m_portCombo->currentText();
    m_portCombo->clear();
    m_portCombo->addItems(ObdConnection::availablePorts());
    int idx = m_portCombo->findText(cur);
    if (idx >= 0) m_portCombo->setCurrentIndex(idx);
}

void ObdOfflineAnalyzer::onObdConnected()
{
    m_connectBtn->setText(tr("\xe2\x97\x8f  \xd0\x92\xd1\x96\xd0\xb4\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87\xd0\xb8\xd1\x82\xd0\xb8"));  // ● Відключити
    m_connectBtn->setEnabled(true);
    m_connectBtn->setStyleSheet(
        "QPushButton {"
        " background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "  stop:0 rgba(110,231,183,0.20), stop:1 rgba(110,231,183,0.08));"
        " color: #6ee7b7; border: 1px solid rgba(110,231,183,0.50);"
        " border-radius: 8px; font-weight:700; font-size:9pt; }"
        "QPushButton:hover { background:rgba(110,231,183,0.15); }");
    m_statusDot->setStyleSheet("background:#6ee7b7; border-radius:4px;");
    m_statusDot->setToolTip(tr("Підключено: %1").arg(m_obdConn->portName()));
    if (m_connStatusTxt) {
        m_connStatusTxt->setText(m_obdConn->portName());
        m_connStatusTxt->setStyleSheet(
            "color:#6ee7b7;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:8px; letter-spacing:2px; background:transparent;");
    }

    if (m_scanStatusLabel) {
        m_scanStatusLabel->setText(
            tr("● Підключено: %1 — натисніть «Сканувати»").arg(m_obdConn->portName()));
        m_scanStatusLabel->setStyleSheet("color:#4fc3a0; font-size:9pt; padding:2px 0;");
    }

    if (m_recordButton) m_recordButton->setEnabled(true);

    statusBar()->showMessage(
        tr("OBD підключено: %1").arg(m_obdConn->portName()), 5000);
}

void ObdOfflineAnalyzer::onObdDisconnected()
{
    m_connectBtn->setText(tr("\xe2\x97\x8b  \xd0\x9f\xd1\x96\xd0\xb4\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87\xd0\xb8\xd1\x82\xd0\xb8"));  // ○ Підключити
    m_connectBtn->setEnabled(true);
    m_connectBtn->setStyleSheet(
        "QPushButton {"
        " background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "  stop:0 #6cb6ff, stop:1 #4a90ff);"
        " color: #070a0e; border: 1px solid #6cb6ff; border-radius: 8px;"
        " font-weight: 700; font-size: 9pt; }"
        "QPushButton:hover {"
        " background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "  stop:0 #80c4ff, stop:1 #5fa0ff); }"
        "QPushButton:disabled { background:#0f1825; color:#2a3c50; border-color:#1a2838; }");
    m_statusDot->setStyleSheet("background:#2a3d55; border-radius:4px;");
    if (m_connStatusTxt) {
        m_connStatusTxt->setText(tr("Offline"));
        m_connStatusTxt->setStyleSheet(
            "color:#7d9ab3;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:8px; letter-spacing:2px; background:transparent;");
    }
    m_statusDot->setToolTip(tr("Статус підключення"));

    if (m_recording) {
        m_recording = false;
        m_recordTimer->stop();
        if (m_recordButton) {
            m_recordButton->setText(tr("\xe2\x97\x8f  Записати OBD"));
            m_recordButton->setStyleSheet(QString());
        }
        if (m_recordStatusLbl) m_recordStatusLbl->hide();
        saveRecording();
    }
    if (m_recordButton) m_recordButton->setEnabled(false);

    if (m_sensorPage)  m_sensorPage->onDisconnected();
    if (m_dashPage)    m_dashPage->onDisconnected();
    if (m_scanStatusLabel) {
        m_scanStatusLabel->setText(tr("● Не підключено до OBD-адаптера"));
        m_scanStatusLabel->setStyleSheet("color:#6c7086; font-size:9pt; padding:2px 0;");
    }
    if (m_scanBtn)    m_scanBtn->setEnabled(true);
    if (m_pendingBtn) m_pendingBtn->setEnabled(true);
    if (m_clearDtcBtn) m_clearDtcBtn->setEnabled(true);
    statusBar()->showMessage(tr("OBD відключено"), 3000);
}

void ObdOfflineAnalyzer::onObdPidUpdated(uint8_t pid, double value, qint64 /*ts*/)
{
    if (m_recording) m_currentSample[pid] = value;

    if (m_sensorPage) m_sensorPage->onPidUpdated(pid, value);
    if (m_dashPage)   m_dashPage->onPidUpdated(pid, value);

    if (m_accelRunning && pid == 0x0D) {
        qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_accelStartMs;
        double secs = elapsed / 1000.0;
        if (m_accelSpeedLabel)
            m_accelSpeedLabel->setText(tr("Швидкість: %1 км/год").arg(static_cast<int>(value)));
        if (m_accelTimeLabel)
            m_accelTimeLabel->setText(tr("Час: %1 с").arg(secs, 0, 'f', 2));
        if (value >= 100.0) {
            m_accelRunning = false;
            if (m_accelStartBtn) m_accelStartBtn->setText(tr("Почати тест"));
            if (m_accelLiveResult)
                m_accelLiveResult->setText(tr("%1 с").arg(secs, 0, 'f', 2));
        }
    }
}

void ObdOfflineAnalyzer::onObdError(const QString &msg)
{
    m_statusDot->setStyleSheet("background:#ff6b7a; border-radius:4px;");
    QMessageBox::warning(this, tr("Помилка OBD"), msg);
    onObdDisconnected();
}

void ObdOfflineAnalyzer::onDtcCodesReceived(const QStringList &codes, bool pending)
{
    if (m_scanBtn)    m_scanBtn->setEnabled(true);
    if (m_pendingBtn) m_pendingBtn->setEnabled(true);

    if (!m_scanTable || !m_scanStatusLabel) return;

    const QString typeStr = pending ? tr("Очікуюча") : tr("Поточна");

    m_scanTable->setRowCount(codes.size());
    for (int row = 0; row < codes.size(); ++row) {
        const QString &code = codes.at(row);
        QString desc = tr("Невідомий код");
        if (!m_dtcDb.isEmpty()) {
            const auto found = m_dtcDb.search(code);
            if (!found.isEmpty()) desc = found.first().description;
        }
        m_scanTable->setItem(row, 0, new QTableWidgetItem(code));
        m_scanTable->setItem(row, 1, new QTableWidgetItem(typeStr));
        m_scanTable->setItem(row, 2, new QTableWidgetItem(desc));
    }

    if (codes.isEmpty()) {
        m_scanStatusLabel->setText(
            pending ? tr("✓ Очікуючих кодів не знайдено")
                    : tr("✓ Поточних кодів несправностей не знайдено"));
        m_scanStatusLabel->setStyleSheet("color:#a3e635; font-size:9pt; padding:2px 0;");
    } else {
        m_scanStatusLabel->setText(
            tr("⚠ Знайдено %1 %2").arg(codes.size())
                .arg(pending ? tr("очікуючих кодів") : tr("кодів несправностей")));
        m_scanStatusLabel->setStyleSheet("color:#fab387; font-size:9pt; padding:2px 0;");
    }
}

void ObdOfflineAnalyzer::onDtcsCleared()
{
    if (m_clearDtcBtn) m_clearDtcBtn->setEnabled(true);
    if (m_scanTable)   m_scanTable->setRowCount(0);
    if (m_scanStatusLabel) {
        m_scanStatusLabel->setText(tr("✓ Коди несправностей успішно очищено"));
        m_scanStatusLabel->setStyleSheet("color:#a3e635; font-size:9pt; padding:2px 0;");
    }
    statusBar()->showMessage(tr("DTC коди очищено"), 4000);
}

// ══════════════════════════════════════════════════
// CSV аналіз — слоти (без змін)
// ══════════════════════════════════════════════════
void ObdOfflineAnalyzer::onOpenFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, tr("Виберіть CSV-файл з логами OBD-II"),
        QString(), tr("CSV файли (*.csv);;Усі файли (*.*)"));
    if (fileName.isEmpty()) return;

    QString error;
    if (!m_parser.loadFile(fileName, error)) {
        QMessageBox::critical(this, tr("Помилка читання CSV логів"), error);
        return;
    }

    m_signalList->clear();
    const QStringList &headers = m_parser.headers();
    for (int i = 1; i < headers.size(); ++i) {
        auto *item = new QListWidgetItem(headers.at(i), m_signalList);
        if (i == 1) item->setSelected(true);
    }

    m_infoLabel->setText(tr("Точок у файлі: %1").arg(m_parser.time().size()));
    m_cursorLabel->setText(tr("Курсор: —"));
    updateChart();
}

void ObdOfflineAnalyzer::onSelectionChanged()   { updateChart(); }

void ObdOfflineAnalyzer::onOpenDtcFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, tr("Виберіть CSV-файл з довідником DTC"),
        QString(), tr("CSV файли (*.csv);;Усі файли (*.*)"));
    if (fileName.isEmpty()) return;

    QString error;
    if (!m_dtcDb.loadFile(fileName, error)) {
        QMessageBox::critical(this, tr("Помилка читання DTC CSV"), error);
        return;
    }
    updateDtcTable(m_dtcSearchEdit->text());
    updateDtcTimelineTable();
}

void ObdOfflineAnalyzer::onOpenDtcLogFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, tr("Виберіть CSV-файл журналу DTC (час + код)"),
        QString(), tr("CSV файли (*.csv);;Усі файли (*.*)"));
    if (fileName.isEmpty()) return;

    QString error;
    if (!m_dtcTimeline.loadFile(fileName, error)) {
        QMessageBox::critical(this, tr("Помилка читання журналу DTC"), error);
        return;
    }
    updateDtcTimelineTable();
}

void ObdOfflineAnalyzer::onDtcSearchTextChanged(const QString &text)
{
    updateDtcTable(text);
}

void ObdOfflineAnalyzer::onDtcTimelineSelectionChanged()
{
    auto selection = m_dtcTimelineTable->selectedItems();
    if (selection.isEmpty()) return;

    int row = m_dtcTimelineTable->currentRow();
    if (row < 0) return;

    bool ok;
    double t = m_dtcTimelineTable->item(row, 0)->text().toDouble(&ok);
    if (ok) focusChartAtTime(t);
}

// ══════════════════════════════════════════════════
// Допоміжні методи
// ══════════════════════════════════════════════════
QString ObdOfflineAnalyzer::formatTime(double seconds) const
{
    if (seconds < 0) seconds = 0;
    int total = static_cast<int>(seconds + 0.5);
    return QString("%1:%2:%3")
        .arg(total / 3600,       2, 10, QChar('0'))
        .arg((total % 3600) / 60, 2, 10, QChar('0'))
        .arg(total % 60,          2, 10, QChar('0'));
}

double ObdOfflineAnalyzer::computeZeroToHundred(const QVector<double> &time,
                                                  const QVector<double> &speed) const
{
    if (time.size() < 2 || speed.size() < 2) return -1.0;
    int n = qMin(time.size(), speed.size());

    int startIdx = -1;
    for (int i = 0; i < n; ++i) {
        if (speed[i] <= 1.0) startIdx = i;
        else if (startIdx != -1) break;
    }
    if (startIdx < 0 || startIdx >= n - 1) return -1.0;

    int endIdx = -1;
    for (int i = startIdx + 1; i < n; ++i)
        if (speed[i] >= 100.0) { endIdx = i; break; }
    if (endIdx < 0) return -1.0;

    double t0 = time[startIdx], t1 = time[endIdx];
    return (t1 > t0) ? t1 - t0 : -1.0;
}

void ObdOfflineAnalyzer::focusChartAtTime(double t)
{
    if (!m_chart) return;
    auto xAxes = m_chart->axes(Qt::Horizontal);
    if (xAxes.isEmpty()) return;
    auto *axisX = qobject_cast<QValueAxis *>(xAxes.first());
    if (!axisX) return;

    double span = axisX->max() - axisX->min();
    if (span <= 0.0) span = 1.0;
    double half = span * 0.25;
    axisX->setRange(t - half, t + half);
}

void ObdOfflineAnalyzer::updateDtcTable(const QString &filterText)
{
    m_dtcTable->clearContents();
    if (m_dtcDb.isEmpty()) { m_dtcTable->setRowCount(0); return; }

    QVector<DtcEntry> list = m_dtcDb.search(filterText);
    m_dtcTable->setRowCount(list.size());
    for (int row = 0; row < list.size(); ++row) {
        m_dtcTable->setItem(row, 0, new QTableWidgetItem(list[row].code));
        m_dtcTable->setItem(row, 1, new QTableWidgetItem(list[row].description));
    }
}

void ObdOfflineAnalyzer::updateDtcTimelineTable()
{
    m_dtcTimelineTable->clearContents();
    if (m_dtcTimeline.isEmpty()) { m_dtcTimelineTable->setRowCount(0); return; }

    const auto &events = m_dtcTimeline.events();
    m_dtcTimelineTable->setRowCount(events.size());
    for (int row = 0; row < events.size(); ++row) {
        const DtcEvent &ev = events.at(row);
        QString desc = "Невідомий код";
        if (!m_dtcDb.isEmpty()) {
            auto found = m_dtcDb.search(ev.code);
            if (!found.isEmpty()) desc = found.first().description;
        }
        m_dtcTimelineTable->setItem(row, 0, new QTableWidgetItem(QString::number(ev.time, 'f', 2)));
        m_dtcTimelineTable->setItem(row, 1, new QTableWidgetItem(formatTime(ev.time)));
        m_dtcTimelineTable->setItem(row, 2, new QTableWidgetItem(ev.code));
        m_dtcTimelineTable->setItem(row, 3, new QTableWidgetItem(desc));
    }
    m_dtcTimelineTable->resizeColumnsToContents();
}

// ══════════════════════════════════════════════════
// updateChart
// ══════════════════════════════════════════════════
void ObdOfflineAnalyzer::updateChart()
{
    m_chart->removeAllSeries();
    for (QAbstractAxis *ax : m_chart->axes()) {
        m_chart->removeAxis(ax);
        delete ax;
    }

    m_resetZoomButton->setEnabled(false);
    m_cursorLabel->setText(tr("Курсор: —"));

    if (m_parser.isEmpty()) return;
    const QVector<double> &time = m_parser.time();
    if (time.isEmpty()) return;

    const auto selected = m_signalList->selectedItems();
    if (selected.isEmpty()) return;

    m_resetZoomButton->setEnabled(true);

    const bool normalize = m_normalizeCheck->isChecked();

    auto *axisX = new QValueAxis();
    axisX->setTitleText("Час, с");
    axisX->setLabelFormat("%.1f");

    double minX = time.first(), maxX = time.last();
    if (minX == maxX) maxX = minX + 1.0;
    axisX->setRange(minX, maxX);
    axisX->setTickCount(11);
    axisX->setMinorTickCount(4);

    const QColor xColor(0x60, 0x70, 0x98);
    axisX->setLabelsBrush(QBrush(xColor));
    axisX->setLinePen(QPen(xColor, 1));
    axisX->setGridLinePen(QPen(QColor(0x18, 0x1c, 0x30), 1, Qt::DashLine));
    axisX->setMinorGridLinePen(QPen(QColor(0x10, 0x14, 0x22), 1, Qt::DotLine));
    axisX->setTitleBrush(QBrush(QColor(0x9A, 0xAF, 0xC2)));
    axisX->setTitleFont(QFont("Segoe UI", 9));
    axisX->setLabelsFont(QFont("Segoe UI", 8));
    m_chart->addAxis(axisX, Qt::AlignBottom);

    const QMap<QString, QVector<double>> &sigMap = m_parser.getSignals();

    // Статистика
    QStringList statsLines;
    double durationSec = maxX - minX;
    double zeroToHundred = -1.0;
    QString speedName;

    for (auto it = sigMap.constBegin(); it != sigMap.constEnd(); ++it) {
        if (it.key().contains("Speed", Qt::CaseInsensitive) &&
            it.key().contains("km/h", Qt::CaseInsensitive)) {
            zeroToHundred = computeZeroToHundred(time, it.value());
            speedName = it.key();
            break;
        }
    }

    const QString firstName = selected.first()->text();
    auto itFirst = sigMap.find(firstName);
    if (itFirst != sigMap.end()) {
        const QVector<double> &vf = itFirst.value();
        int n = qMin(time.size(), vf.size());
        QVector<double> lim(vf.begin(), vf.begin() + n);
        auto maxP = m_analyzer.findMax(lim);
        auto minP = m_analyzer.findMin(lim);
        double avg = m_analyzer.average(lim);

        statsLines
            << tr("Сигнал: %1").arg(firstName)
            << tr("min = %1 | max = %2 | avg = %3")
                   .arg(minP.first, 0, 'f', 1)
                   .arg(maxP.first, 0, 'f', 1)
                   .arg(avg,        0, 'f', 1);

        if (firstName.contains("Temp", Qt::CaseInsensitive) && maxP.first > 100.0)
            statsLines << tr("<span style='color:#f38ba8;font-weight:bold;'>"
                             "&#9888; УВАГА: можливий перегрів (&gt; 100 °C)</span>");
    }

    if (zeroToHundred > 0.0)
        statsLines << tr("Розгін 0–100 (за %1): %2 с (%3)")
                          .arg(speedName)
                          .arg(zeroToHundred, 0, 'f', 2)
                          .arg(formatTime(zeroToHundred));
    else
        statsLines << tr("Розгін 0–100: недоступний");

    statsLines << tr("Тривалість: %1 с (%2)")
                      .arg(durationSec, 0, 'f', 1)
                      .arg(formatTime(durationSec));

    m_infoLabel->setText(statsLines.join("<br>"));

    // ── Серії ──
    const QColor kColors[] = {
        {0x4f, 0xc3, 0xf7}, {0xa3, 0xe6, 0x35}, {0xfb, 0x92, 0x3c},
        {0xc0, 0x84, 0xfc}, {0xf4, 0x72, 0xb6}, {0xfb, 0xbf, 0x24},
        {0x34, 0xd3, 0x99}, {0xf8, 0x71, 0x71},
    };
    const int kN = static_cast<int>(sizeof(kColors) / sizeof(kColors[0]));

    int signalIndex = 0;
    for (QListWidgetItem *item : selected) {
        const QString paramName = item->text();
        auto it = sigMap.find(paramName);
        if (it == sigMap.end()) continue;

        const QVector<double> &values = it.value();
        int n = qMin(time.size(), values.size());
        if (n <= 0) continue;

        double localMin = std::numeric_limits<double>::max();
        double localMax = std::numeric_limits<double>::lowest();
        for (int i = 0; i < n; ++i) {
            localMin = qMin(localMin, values[i]);
            localMax = qMax(localMax, values[i]);
        }
        if (localMin == localMax) localMax = localMin + 1.0;
        double range = localMax - localMin;

        auto *series = new QLineSeries();
        series->setName(paramName);

        const QColor &sColor = kColors[signalIndex % kN];
        series->setPen(QPen(sColor, 2));

        for (int i = 0; i < n; ++i) {
            double y = normalize ? (values[i] - localMin) / range * 100.0 : values[i];
            series->append(time[i], y);
        }

        auto *axisY = new QValueAxis();
        if (normalize) {
            axisY->setTitleText(paramName + " (%)");
            axisY->setRange(0.0, 100.0);
        } else {
            axisY->setTitleText(paramName);
            double margin = range * 0.05;
            axisY->setRange(localMin - margin, localMax + margin);
        }
        axisY->setLabelFormat("%.1f");
        axisY->setTickCount(9);
        axisY->setMinorTickCount(3);
        axisY->setLabelsBrush(QBrush(sColor));
        axisY->setLinePen(QPen(sColor.darker(130), 1));
        axisY->setGridLinePen(QPen(QColor(45, 47, 65), 1, Qt::DashLine));
        axisY->setMinorGridLinePen(QPen(QColor(35, 37, 50), 1, Qt::DotLine));
        axisY->setTitleBrush(QBrush(sColor));
        axisY->setTitleFont(QFont("Segoe UI", 8));
        axisY->setLabelsFont(QFont("Segoe UI", 7));

        Qt::Alignment align = (signalIndex % 2 == 0) ? Qt::AlignLeft : Qt::AlignRight;
        m_chart->addAxis(axisY, align);
        m_chart->addSeries(series);
        series->attachAxis(axisX);
        series->attachAxis(axisY);

        connect(series, &QLineSeries::hovered,
                this, [this, paramName, normalize, localMin, range](const QPointF &p, bool state) {
                    if (!state) return;
                    double realVal = normalize ? (p.y() / 100.0) * range + localMin : p.y();
                    m_cursorLabel->setText(
                        tr("Курсор: %1 = %2 (відн.=%3), t = %4 с (%5)")
                            .arg(paramName)
                            .arg(realVal, 0, 'f', 2)
                            .arg(p.y(),   0, 'f', 1)
                            .arg(p.x(),   0, 'f', 2)
                            .arg(formatTime(p.x())));
                });

        ++signalIndex;
    }

    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);
}

// ══════════════════════════════════════════════════
// OBD запис у CSV
// ══════════════════════════════════════════════════
void ObdOfflineAnalyzer::onRecordToggle()
{
    if (m_recording) {
        m_recording = false;
        m_recordTimer->stop();
        m_recordButton->setText(tr("\xe2\x97\x8f  Записати OBD"));
        m_recordButton->setStyleSheet(QString());
        m_recordStatusLbl->hide();
        statusBar()->showMessage(
            tr("Запис зупинено (%1 рядків)").arg(m_recordTimes.size()), 3000);
        saveRecording();
    } else {
        m_recording = true;
        m_recordStartMs = QDateTime::currentMSecsSinceEpoch();
        m_recordTimes.clear();
        m_recordedData.clear();
        m_currentSample.clear();
        m_recordTimer->start();
        m_recordButton->setText(tr("\xe2\x96\xa0  Зупинити запис"));
        m_recordButton->setStyleSheet(
            "QPushButton {"
            " background: rgba(243,139,168,0.15); color: #f38ba8;"
            " border: 1px solid rgba(243,139,168,0.45); border-radius: 6px;"
            " padding: 5px 14px; min-height: 28px; font-weight: bold; }"
            "QPushButton:hover { background: rgba(243,139,168,0.25); }");
        m_recordStatusLbl->setText(tr("\xe2\x97\x8f 00:00  0 рядків"));
        m_recordStatusLbl->show();
        statusBar()->showMessage(tr("Запис OBD розпочато..."), 3000);
    }
}

void ObdOfflineAnalyzer::saveRecording()
{
    if (m_recordTimes.isEmpty()) {
        QMessageBox::information(this, tr("Запис OBD"),
            tr("Немає даних для збереження."));
        return;
    }

    const QString ts = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Зберегти лог OBD"),
        QString("obd_log_%1.csv").arg(ts),
        tr("CSV файли (*.csv);;Усі файли (*.*)"));
    if (path.isEmpty()) return;

    const QVector<uint8_t> allPids =
        {0x0C, 0x0D, 0x05, 0x04, 0x0F, 0x11, 0x2F, 0x0B, 0x10, 0x5E, 0x33};

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, tr("Помилка"),
            tr("Не вдалося зберегти файл:\n%1").arg(path));
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    // header
    out << "Time (s)";
    QVector<uint8_t> active;
    for (uint8_t p : allPids) {
        if (m_recordedData.contains(p)) {
            active.append(p);
            out << "," << pidName(p);
        }
    }
    out << "\n";

    // rows
    for (int i = 0; i < m_recordTimes.size(); ++i) {
        out << QString::number(m_recordTimes[i], 'f', 3);
        for (uint8_t p : active) {
            const auto &v = m_recordedData[p];
            out << "," << QString::number(i < v.size() ? v[i] : 0.0, 'f', 2);
        }
        out << "\n";
    }
    file.close();

    statusBar()->showMessage(tr("Лог збережено: %1").arg(path), 6000);

    if (QMessageBox::question(this, tr("Завантажити лог?"),
            tr("Лог збережено (%1 рядків).\nЗавантажити його в аналізатор?")
                .arg(m_recordTimes.size()),
            QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes)
    {
        QString err;
        if (m_parser.loadFile(path, err)) {
            m_signalList->clear();
            const QStringList &hdrs = m_parser.headers();
            for (int i = 1; i < hdrs.size(); ++i) {
                auto *item = new QListWidgetItem(hdrs.at(i), m_signalList);
                if (i == 1) item->setSelected(true);
            }
            m_infoLabel->setText(tr("Точок у файлі: %1").arg(m_parser.time().size()));
            m_cursorLabel->setText(tr("Курсор: —"));
            updateChart();
            navigateTo(1);
        } else {
            QMessageBox::warning(this, tr("Помилка завантаження"), err);
        }
    }
}
