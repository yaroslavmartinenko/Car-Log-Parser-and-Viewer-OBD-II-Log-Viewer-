#pragma once

#include <QString>
#include <QVector>

struct DtcEvent
{
    double time;   // секунда
    QString code;  // Pxxxx
};

/**
 * @brief Журнал помилок OBD-II (код + час появи).
 *
 * Формат CSV:
 * Time (s);Code
 * 5.0;P0300
 * 12.5;P0420
 */
class DtcTimeline
{
public:
    DtcTimeline() = default;

    bool loadFile(const QString &fileName, QString &error);

    const QVector<DtcEvent> &events() const { return m_events; }
    bool isEmpty() const { return m_events.isEmpty(); }

private:
    QChar detectDelimiter(const QString &line) const;

private:
    QVector<DtcEvent> m_events;
};
