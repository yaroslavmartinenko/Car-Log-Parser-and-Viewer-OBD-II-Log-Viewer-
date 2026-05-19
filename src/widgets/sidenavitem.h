#pragma once
#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QStyleOption>
#include <functional>

class SideNavItem : public QWidget
{
public:
    SideNavItem(const QString &icon, const QString &label, QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFixedHeight(40);
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        auto *lay = new QHBoxLayout(this);
        lay->setContentsMargins(16, 0, 14, 0);
        lay->setSpacing(11);

        m_iconLbl = new QLabel(icon, this);
        m_iconLbl->setFixedSize(20, 20);
        m_iconLbl->setAlignment(Qt::AlignCenter);
        m_iconLbl->setFont(QFont("Segoe UI Symbol", 11));

        m_textLbl = new QLabel(label, this);
        m_textLbl->setFont(QFont("Segoe UI", 10));

        lay->addWidget(m_iconLbl);
        lay->addWidget(m_textLbl, 1);

        setActive(false);
    }

    void setActive(bool active)
    {
        m_active = active;
        applyStyle(active, false);
        update();
    }

    std::function<void()> onClick;

protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton && onClick) onClick();
        QWidget::mousePressEvent(e);
    }
    void enterEvent(QEnterEvent *) override { if (!m_active) applyStyle(false, true); }
    void leaveEvent(QEvent *)      override { applyStyle(m_active, false); }

    void paintEvent(QPaintEvent *) override {
        QStyleOption opt;
        opt.initFrom(this);
        QPainter p(this);
        style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
        if (m_active) {
            p.setRenderHint(QPainter::Antialiasing);
            const QColor bar(0x6c, 0xb6, 0xff);
            for (int i = 3; i >= 1; --i) {
                QColor gc = bar; gc.setAlpha(18 * i);
                p.setPen(Qt::NoPen);
                p.setBrush(gc);
                p.drawRoundedRect(-1, 10 - i, 3 + i*2, height() - 20 + i*2, 2.0, 2.0);
            }
            p.setBrush(bar);
            p.drawRoundedRect(0, 10, 3, height() - 20, 2.0, 2.0);
        }
    }

private:
    void applyStyle(bool active, bool hover)
    {
        if (active) {
            setStyleSheet(
                "SideNavItem {"
                " background: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
                "  stop:0 rgba(108,182,255,28), stop:1 rgba(108,182,255,6));"
                " border: 1px solid rgba(108,182,255,50);"
                " border-radius: 10px; }");
            m_iconLbl->setStyleSheet("color:#6cb6ff; background:transparent;");
            m_textLbl->setStyleSheet("color:#eef2f6; font-weight:600; background:transparent;");
        } else if (hover) {
            setStyleSheet(
                "SideNavItem { background: rgba(125,154,179,18);"
                " border: 1px solid transparent; border-radius: 10px; }");
            m_iconLbl->setStyleSheet("color:#c0cdd8; background:transparent;");
            m_textLbl->setStyleSheet("color:#c0cdd8; background:transparent;");
        } else {
            setStyleSheet(
                "SideNavItem { background: transparent;"
                " border: 1px solid transparent; border-radius: 10px; }");
            m_iconLbl->setStyleSheet("color:#7d9ab3; background:transparent;");
            m_textLbl->setStyleSheet("color:#a4b5c4; background:transparent;");
        }
    }

    bool    m_active  = false;
    QLabel *m_iconLbl = nullptr;
    QLabel *m_textLbl = nullptr;
};
