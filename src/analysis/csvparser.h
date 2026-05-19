#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <QMap>

/**
 * @brief Клас для парсингу CSV-логів OBD-II.
 *
 * Очікується формат:
 * Time (s);Engine RPM;Vehicle Speed (km/h);Coolant Temp (°C)
 * 0.0;850;0;78
 * 1.0;1500;20;80
 *
 * Підтримуються роздільники ',' та ';'.
 * Десятковий роздільник: крапка або кома (кома замінюється на крапку).
 */
class CsvParser
{
public:
    CsvParser();

    /**
     * @brief Завантажити файл CSV.
     * @param fileName шлях до файлу
     * @param error текст помилки у разі невдачі
     * @return true, якщо файл успішно розпарсений
     */
    bool loadFile(const QString &fileName, QString &error);

    /// Вектор часу (секунди)
    const QVector<double> &time() const { return m_time; }

    /// Карта: назва параметра -> вектор значень
    const QMap<QString, QVector<double>> &getSignals() const { return m_signals; }

    /// Заголовки колонок
    const QStringList &headers() const { return m_headers; }

    /// Перевірка, чи є хоч якісь дані
    bool isEmpty() const { return m_time.isEmpty() || m_signals.isEmpty(); }


private:
    void clear();
    QChar detectDelimiter(const QString &headerLine) const;
    bool parseDataLine(const QString &line, int expectedColumns);

private:
    QVector<double> m_time;
    QMap<QString, QVector<double>> m_signals;
    QStringList m_headers;
    QChar m_delimiter;
};
