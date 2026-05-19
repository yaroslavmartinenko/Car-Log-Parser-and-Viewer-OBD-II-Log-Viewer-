#include "analyzer.h"

Analyzer::Analyzer()
{
}

QPair<double, int> Analyzer::findMax(const QVector<double> &data) const
{
    if (data.isEmpty())
        return qMakePair(0.0, -1);

    double maxVal = data[0];
    int maxIdx = 0;

    for (int i = 1; i < data.size(); ++i) {
        if (data[i] > maxVal) {
            maxVal = data[i];
            maxIdx = i;
        }
    }

    return qMakePair(maxVal, maxIdx);
}

QPair<double, int> Analyzer::findMin(const QVector<double> &data) const
{
    if (data.isEmpty())
        return qMakePair(0.0, -1);

    double minVal = data[0];
    int minIdx = 0;

    for (int i = 1; i < data.size(); ++i) {
        if (data[i] < minVal) {
            minVal = data[i];
            minIdx = i;
        }
    }

    return qMakePair(minVal, minIdx);
}

double Analyzer::average(const QVector<double> &data) const
{
    if (data.isEmpty())
        return 0.0;

    double sum = 0.0;
    for (double v : data) {
        sum += v;
    }
    return sum / static_cast<double>(data.size());
}
