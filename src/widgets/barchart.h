#pragma once
#include <QWidget>
#include <QVector>
#include <QString>
#include <QColor>

class BarChart : public QWidget
{
    Q_OBJECT
public:
    explicit BarChart(QColor color = QColor(0x6c, 0xb6, 0xff), QWidget *parent = nullptr);
    void setData(const QVector<double> &values, const QStringList &labels = {});
    void clear();

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<double> m_data;
    QStringList     m_labels;
    QColor          m_color;
};
