#pragma once

#include <QVector>
#include <QPair>

/**
 * @brief Базовий клас для аналізу часових рядів.
 * Поки що: мін/макс/середнє. Потім можна розширити
 * під аномалії, 0–100 км/год і т.д.
 */
class Analyzer
{
public:
    Analyzer();

    /// Знайти максимум та його індекс
    QPair<double, int> findMax(const QVector<double> &data) const;

    /// Знайти мінімум та його індекс
    QPair<double, int> findMin(const QVector<double> &data) const;

    /// Обчислити середнє значення
    double average(const QVector<double> &data) const;
};
