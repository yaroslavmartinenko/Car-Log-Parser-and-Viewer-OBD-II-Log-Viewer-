#pragma once

#include <QMainWindow>
#include <QWidget>
#include <QPushButton>
#include <QListWidget>
#include <QLabel>
#include <QCheckBox>
#include <QLineEdit>
#include <QTableWidget>
#include <QStackedWidget>
#include <QComboBox>
#include <QFrame>
#include <QTimer>
#include <QMap>
#include <QThread>
#include <QVector>

#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QChart>

#include "csvparser.h"
#include "analyzer.h"
#include "dtcdatabase.h"
#include "dtctimeline.h"
#include "obdconnection.h"
#include "homescreen.h"
#include "sensorpage.h"
#include "dashboardpage.h"
#include "fuelstatspage.h"
#include "accelpage.h"
#include "sidenavitem.h"

QT_BEGIN_NAMESPACE
namespace Ui { class ObdOfflineAnalyzer; }
QT_END_NAMESPACE

// Кастомний ChartView з зумом та панорамою
class ObdChartView : public QChartView
{
    Q_OBJECT
public:
    explicit ObdChartView(QChart *chart, QWidget *parent = nullptr);

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    bool   m_panning;
    QPoint m_lastPos;
};

// ──────────────────────────────────────────────────
class ObdOfflineAnalyzer : public QMainWindow
{
    Q_OBJECT

public:
    explicit ObdOfflineAnalyzer(QWidget *parent = nullptr);
    ~ObdOfflineAnalyzer() override;

private slots:
    // CSV / аналіз
    void onOpenFile();
    void onSelectionChanged();
    void onOpenDtcFile();
    void onOpenDtcLogFile();
    void onDtcSearchTextChanged(const QString &text);
    void onDtcTimelineSelectionChanged();
    void onRecordToggle();

    // OBD підключення
    void onConnectClicked();
    void onRefreshPorts();
    void onObdConnected();
    void onObdDisconnected();
    void onObdPidUpdated(uint8_t pid, double value, qint64 ts);
    void onObdError(const QString &msg);

    // DTC scan/clear
    void onDtcCodesReceived(const QStringList &codes, bool pending);
    void onDtcsCleared();

private:
    // Побудова UI
    void    setupUiCustom();
    QWidget *buildSidebar();
    QWidget *buildHeader();
    QWidget *buildAnalysisPage();
    QWidget *buildDtcPage();
    QWidget *buildAccelPage();
    void    navigateTo(int pageIdx);

    // Логіка графіка
    void updateChart();
    void updateDtcTable(const QString &filterText);
    void updateDtcTimelineTable();
    void focusChartAtTime(double t);
    QString formatTime(double seconds) const;
    double  computeZeroToHundred(const QVector<double> &time,
                                  const QVector<double> &speed) const;
    void saveRecording();

private:
    Ui::ObdOfflineAnalyzer *ui;

    // Дані
    CsvParser   m_parser;
    Analyzer    m_analyzer;
    DtcDatabase m_dtcDb;
    DtcTimeline m_dtcTimeline;

    // OBD
    ObdConnection *m_obdConn = nullptr;
    QThread       *m_obdThread = nullptr;

    // ── Навігація ──
    QStackedWidget *m_stack            = nullptr;
    QWidget        *m_sidebar          = nullptr;
    QPushButton    *m_backButton       = nullptr;
    QPushButton    *m_toggleSidebarBtn = nullptr;
    QLabel         *m_pageTitleLbl     = nullptr;
    QLabel         *m_breadcrumbLbl    = nullptr;
    SideNavItem    *m_navBtns[7]       = {};

    // ── Панель підключення ──
    QComboBox   *m_portCombo      = nullptr;
    QPushButton *m_refreshPorts   = nullptr;
    QPushButton *m_connectBtn     = nullptr;
    QLabel      *m_statusDot      = nullptr;
    QLabel      *m_connStatusTxt  = nullptr;

    // ── Сторінки ──
    HomeScreen    *m_homeScreen  = nullptr;   // index 0
    // index 1 = CSV Analysis (buildAnalysisPage)
    SensorPage    *m_sensorPage  = nullptr;   // index 2
    DashboardPage *m_dashPage    = nullptr;   // index 3
    // index 4 = DTC Reference (buildDtcPage)
    // index 5 = Acceleration Test (buildAccelPage)
    AccelPage     *m_accelPage   = nullptr;
    // index 6 = Fuel Statistics
    FuelStatsPage *m_fuelStatsPage = nullptr;

    // ── Віджети сторінки аналізу ──
    QPushButton  *m_openButton       = nullptr;
    QPushButton  *m_resetZoomButton  = nullptr;
    QCheckBox    *m_normalizeCheck   = nullptr;
    QPushButton  *m_openDtcButton    = nullptr;
    QPushButton  *m_openDtcLogButton = nullptr;
    QPushButton  *m_recordButton     = nullptr;
    QLabel       *m_recordStatusLbl  = nullptr;

    // OBD live recording
    bool         m_recording         = false;
    qint64       m_recordStartMs     = 0;
    QTimer      *m_recordTimer       = nullptr;
    QMap<uint8_t, double>          m_currentSample;
    QVector<double>                m_recordTimes;
    QMap<uint8_t, QVector<double>> m_recordedData;

    QListWidget  *m_signalList       = nullptr;
    ObdChartView *m_chartView        = nullptr;
    QChart       *m_chart            = nullptr;
    QLabel       *m_infoLabel        = nullptr;
    QLabel       *m_cursorLabel      = nullptr;

    QLineEdit    *m_dtcSearchEdit    = nullptr;
    QTableWidget *m_dtcTable         = nullptr;
    QTableWidget *m_dtcTimelineTable = nullptr;

    // ── Сторінка DTC — сканер ──
    QLabel       *m_scanStatusLabel  = nullptr;
    QTableWidget *m_scanTable        = nullptr;
    QPushButton  *m_scanBtn          = nullptr;
    QPushButton  *m_pendingBtn       = nullptr;
    QPushButton  *m_clearDtcBtn      = nullptr;

    // ── Сторінка тесту прискорення ──
    QLabel      *m_accelCsvResult  = nullptr;
    QLabel      *m_accelSpeedLabel = nullptr;
    QLabel      *m_accelTimeLabel  = nullptr;
    QLabel      *m_accelLiveResult = nullptr;
    QPushButton *m_accelStartBtn   = nullptr;
    bool         m_accelRunning    = false;
    qint64       m_accelStartMs    = 0;
};
