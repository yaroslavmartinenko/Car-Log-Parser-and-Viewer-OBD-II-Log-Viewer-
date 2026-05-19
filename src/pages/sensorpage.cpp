#include "sensorpage.h"
#include "obdpids.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QFrame>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>

// ══════════════════════════════════════════════════
//  ChipDiagram
// ══════════════════════════════════════════════════
ChipDiagram::ChipDiagram(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(280, 320);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ChipDiagram::setActivePid(uint8_t pid, const QString &name)
{
    m_pid  = pid;
    m_name = name;
    update();
}

void ChipDiagram::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const double cx = width()  / 2.0;
    const double cy = height() / 2.0;
    p.translate(cx, cy);

    int litIndex = (m_pid != 0xFF) ? (m_pid % 32) : -1;

    const double inner = 80.0;
    const double outer = 130.0;
    int pinIdx = 0;
    const char *sides[] = {"top","right","bottom","left"};

    for (int s = 0; s < 4; ++s) {
        for (int i = 0; i < 8; ++i) {
            int idx = pinIdx++;
            bool lit = (idx == litIndex);
            double t = (i + 0.5) / 8.0;
            QPointF a, b;
            if (qstrcmp(sides[s], "top")    == 0) { a = {-inner + 2*inner*t, -inner}; b = {a.x(), -outer}; }
            if (qstrcmp(sides[s], "bottom") == 0) { a = {-inner + 2*inner*t,  inner}; b = {a.x(),  outer}; }
            if (qstrcmp(sides[s], "left")   == 0) { a = {-inner, -inner + 2*inner*t}; b = {-outer, a.y()}; }
            if (qstrcmp(sides[s], "right")  == 0) { a = { inner, -inner + 2*inner*t}; b = { outer, a.y()}; }

            QColor c = lit ? QColor(108,182,255,255) : QColor(125,154,179,64);
            p.setPen(QPen(c, lit ? 1.8 : 1.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, b);
            p.setBrush(lit ? QColor(108,182,255,255) : QColor(125,154,179,102));
            p.setPen(Qt::NoPen);
            p.drawEllipse(b, lit ? 4.0 : 2.5, lit ? 4.0 : 2.5);
        }
    }

    // Chip body
    QRadialGradient chipFace(0, -20, 110);
    chipFace.setColorAt(0, QColor(40, 60, 80, 240));
    chipFace.setColorAt(1, QColor(15, 20, 28, 240));
    p.setBrush(chipFace);
    p.setPen(QPen(QColor(108,182,255,102), 1.5));
    p.drawRoundedRect(QRectF(-80, -80, 160, 160), 8, 8);

    // Inner edge
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(216,224,231,15), 1));
    p.drawRoundedRect(QRectF(-72, -72, 144, 144), 4, 4);

    // Notch
    p.setBrush(QColor(125,154,179,76));
    p.setPen(QPen(QColor(108,182,255,102)));
    p.drawEllipse(QPointF(-65, -65), 4, 4);

    // Core silicon
    p.setBrush(QColor(7, 10, 14, 230));
    p.setPen(QPen(QColor(108,182,255,64), 1));
    p.drawRoundedRect(QRectF(-44, -44, 88, 88), 2, 2);

    // Die markings
    QFont f("JetBrains Mono", 9, QFont::Normal);
    f.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    p.setFont(f);
    p.setPen(QColor(108,182,255,180));
    p.drawText(QRectF(-44, -22, 88, 14), Qt::AlignCenter, "ECU-2401");

    f.setPointSize(7);
    p.setFont(f);
    p.setPen(QColor(125,154,179,128));
    p.drawText(QRectF(-44, -6, 88, 10), Qt::AlignCenter, "OBD-II PROCESSOR");

    QString pidStr = m_pid == 0xFF
        ? "PID PROBE —"
        : QString("PID 0x%1").arg(m_pid, 2, 16, QChar('0')).toUpper();
    p.setPen(QColor(125,154,179,102));
    p.drawText(QRectF(-44, 6, 88, 10), Qt::AlignCenter, pidStr);

    // Center pulse
    p.setBrush(QColor(108,182,255,230));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(0, 26), 3, 3);
}

// ══════════════════════════════════════════════════
//  SensorPage
// ══════════════════════════════════════════════════
SensorPage::SensorPage(QWidget *parent) : QWidget(parent)
{
    setStyleSheet("SensorPage { background-color: #070a0e; }");

    auto *rootRow = new QHBoxLayout(this);
    rootRow->setContentsMargins(12, 12, 12, 12);
    rootRow->setSpacing(14);

    // ── LEFT: Chip + active sensor card ──
    auto *leftPanel = new QFrame(this);
    leftPanel->setObjectName("leftPanel");
    leftPanel->setStyleSheet(
        "QFrame#leftPanel {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.07);"
        " border-radius: 16px; }");
    leftPanel->setMaximumWidth(420);

    auto *leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(0);

    // Card head
    auto *headRow = new QHBoxLayout();
    headRow->setContentsMargins(22, 18, 22, 14);
    auto *cardTitle = new QLabel(tr("ECU Probe"), leftPanel);
    cardTitle->setStyleSheet("color:#d8e0e7; font-size:13pt; font-weight:600; background:transparent;");
    auto *liveLbl = new QLabel("LIVE", leftPanel);
    liveLbl->setStyleSheet(
        "color:#7d9ab3;"
        " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
        " font-size:8pt; letter-spacing:3px; background:transparent;");
    headRow->addWidget(cardTitle);
    headRow->addStretch();
    headRow->addWidget(liveLbl);
    leftLay->addLayout(headRow);

    m_chip = new ChipDiagram(leftPanel);
    leftLay->addWidget(m_chip, 1);

    // Active sensor info row
    auto *infoRow = new QHBoxLayout();
    infoRow->setContentsMargins(18, 0, 18, 18);
    infoRow->setSpacing(10);

    auto makeInfoBox = [&](const QString &label, QLabel **valOut) -> QFrame * {
        auto *box = new QFrame(leftPanel);
        box->setStyleSheet(
            "QFrame { background: rgba(7,10,14,0.4);"
            " border: 1px solid rgba(216,224,231,0.06);"
            " border-radius: 10px; }");
        auto *bl = new QVBoxLayout(box);
        bl->setContentsMargins(12, 10, 12, 10);
        bl->setSpacing(3);
        auto *l = new QLabel(label.toUpper(), box);
        l->setStyleSheet(
            "color:#7d9ab3;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:8pt; letter-spacing:2px; background:transparent;");
        auto *v = new QLabel(QString(QChar(0x2014)), box);
        v->setStyleSheet(
            "color:#6cb6ff;"
            " font-family:'JetBrains Mono','Consolas','Courier New',monospace;"
            " font-size:14pt; font-weight:600; background:transparent;");
        bl->addWidget(l);
        bl->addWidget(v);
        *valOut = v;
        return box;
    };

    auto *pidBox = makeInfoBox(tr("Активний PID"), &m_activePidL);
    auto *valBox = makeInfoBox(tr("Поточне значення"), &m_activeValL);

    // Stack name under PID box
    auto *pidWrap = new QVBoxLayout();
    pidWrap->setSpacing(2);
    pidWrap->addWidget(pidBox);
    m_activeNameL = new QLabel(tr("Виберіть рядок"), leftPanel);
    m_activeNameL->setStyleSheet("color:#8ea3b6; font-size:9pt; padding-left:6px; background:transparent;");
    pidWrap->addWidget(m_activeNameL);

    infoRow->addLayout(pidWrap, 1);
    infoRow->addWidget(valBox, 1);
    leftLay->addLayout(infoRow);

    rootRow->addWidget(leftPanel, 5);

    // ── RIGHT: status + table ──
    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(8);

    m_statusLbl = new QLabel(
        tr("OBD не підключено — підключіться через бічну панель"), this);
    m_statusLbl->setAlignment(Qt::AlignCenter);
    m_statusLbl->setStyleSheet(
        "color:#5e7689; font-size:10pt; background:transparent;"
        "padding:8px; border:1px dashed rgba(108,182,255,0.18); border-radius:8px;");

    auto *tableCard = new QFrame(this);
    tableCard->setObjectName("tableCard");
    tableCard->setStyleSheet(
        "QFrame#tableCard {"
        " background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "  stop:0 rgba(125,154,179,0.06), stop:1 rgba(125,154,179,0.02));"
        " border: 1px solid rgba(216,224,231,0.07);"
        " border-radius: 16px; }");
    auto *tcLay = new QVBoxLayout(tableCard);
    tcLay->setContentsMargins(0, 0, 0, 0);
    tcLay->setSpacing(0);

    auto *tcHead = new QHBoxLayout();
    tcHead->setContentsMargins(22, 18, 22, 14);
    auto *tcTitle = new QLabel(tr("Список датчиків"), tableCard);
    tcTitle->setStyleSheet("color:#d8e0e7; font-size:13pt; font-weight:600; background:transparent;");
    tcHead->addWidget(tcTitle);
    tcHead->addStretch();
    tcLay->addLayout(tcHead);

    m_table = new QTableWidget(tableCard);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({tr("PID"), tr("Назва"), tr("Значення"), tr("Од.")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    m_table->setColumnWidth(0, 80);
    m_table->setColumnWidth(2, 110);
    m_table->setColumnWidth(3, 70);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);

    const QVector<PidDef> pids = standardPids();
    m_table->setRowCount(pids.size());
    for (int i = 0; i < pids.size(); ++i) {
        const auto &pd = pids[i];
        m_pidRow[pd.pid] = i;
        m_rowPid[i] = pd.pid;
        m_rowName[i] = pd.name;

        auto *pidItem  = new QTableWidgetItem(QString("0x%1").arg(pd.pid, 2, 16, QChar('0')).toUpper());
        auto *nameItem = new QTableWidgetItem(pd.name);
        auto *valItem  = new QTableWidgetItem(QString(QChar(0x2014)));
        auto *unitItem = new QTableWidgetItem(pd.unit);

        pidItem->setForeground(QColor(0x6c, 0xb6, 0xff));
        pidItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        valItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        unitItem->setTextAlignment(Qt::AlignCenter);
        valItem->setForeground(QColor(0x3a, 0x4d, 0x62));

        m_table->setItem(i, 0, pidItem);
        m_table->setItem(i, 1, nameItem);
        m_table->setItem(i, 2, valItem);
        m_table->setItem(i, 3, unitItem);
    }
    tcLay->addWidget(m_table, 1);

    rightCol->addWidget(m_statusLbl);
    rightCol->addWidget(tableCard, 1);
    rootRow->addLayout(rightCol, 7);

    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &SensorPage::onRowSelected);

    if (!pids.isEmpty()) m_table->selectRow(0);
}

void SensorPage::onRowSelected()
{
    auto rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty()) return;
    int row = rows.first().row();
    uint8_t pid = m_rowPid.value(row, 0xFF);
    QString name = m_rowName.value(row);
    m_chip->setActivePid(pid, name);
    m_activePidL->setText(QString("0x%1").arg(pid, 2, 16, QChar('0')).toUpper());
    m_activeNameL->setText(name);
    auto *valItem = m_table->item(row, 2);
    if (valItem) m_activeValL->setText(valItem->text());
}

void SensorPage::onPidUpdated(uint8_t pid, double value)
{
    m_statusLbl->hide();
    auto it = m_pidRow.find(pid);
    if (it == m_pidRow.end()) return;
    int row = it.value();
    auto *valItem = m_table->item(row, 1);
    QTableWidgetItem *displayItem = m_table->item(row, 2);
    if (!displayItem) return;
    QString formatted = QString::number(value, 'f', 2);
    displayItem->setText(formatted);
    displayItem->setForeground(QColor(0x6c, 0xb6, 0xff));

    // Update active value if this row is selected
    auto sel = m_table->selectionModel()->selectedRows();
    if (!sel.isEmpty() && sel.first().row() == row) {
        m_activeValL->setText(formatted);
    }
    Q_UNUSED(valItem);
}

void SensorPage::onDisconnected()
{
    m_statusLbl->show();
    for (int r = 0; r < m_table->rowCount(); ++r) {
        auto *item = m_table->item(r, 2);
        if (item) {
            item->setText(QString(QChar(0x2014)));
            item->setForeground(QColor(0x2a, 0x38, 0x50));
        }
    }
    m_activeValL->setText(QString(QChar(0x2014)));
}
