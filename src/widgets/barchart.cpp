#include "barchart.h"
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QLinearGradient>
#include <QFont>
#include <algorithm>

BarChart::BarChart(QColor color, QWidget *parent)
    : QWidget(parent), m_color(color)
{
    setMinimumHeight(180);
}

void BarChart::setData(const QVector<double> &values, const QStringList &labels)
{
    m_data = values;
    m_labels = labels;
    update();
}

void BarChart::clear()
{
    m_data.clear();
    m_labels.clear();
    update();
}

void BarChart::paintEvent(QPaintEvent *)
{
    if (m_data.isEmpty()) return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const double w = width();
    const double h = height();
    const double labelH = m_labels.isEmpty() ? 0.0 : 22.0;
    const double chartH = h - labelH;
    double mx = *std::max_element(m_data.cbegin(), m_data.cend());
    if (mx <= 0) mx = 1;

    const int n = m_data.size();
    const double gap = 8.0;
    const double barW = (w - gap * (n - 1)) / n;

    QFont lf("JetBrains Mono", 9);
    p.setFont(lf);

    for (int i = 0; i < n; ++i) {
        double v = m_data[i];
        double bh = (v / mx) * (chartH - 6);
        if (bh < 2) bh = 2;
        double x = i * (barW + gap);
        double y = chartH - bh;

        QLinearGradient g(0, y, 0, y + bh);
        QColor c1 = m_color; c1.setAlphaF(0.95);
        QColor c2 = m_color; c2.setAlphaF(0.25);
        g.setColorAt(0, c1);
        g.setColorAt(1, c2);
        p.setBrush(g);
        p.setPen(QPen(m_color, 1));
        p.drawRoundedRect(QRectF(x, y, barW, bh), 4, 4);

        if (i < m_labels.size()) {
            p.setPen(QColor(0x7d, 0x9a, 0xb3));
            QString lbl = m_labels[i];
            int lw = p.fontMetrics().horizontalAdvance(lbl);
            p.drawText(QPointF(x + barW / 2.0 - lw / 2.0, h - 6), lbl);
        }
    }
}
