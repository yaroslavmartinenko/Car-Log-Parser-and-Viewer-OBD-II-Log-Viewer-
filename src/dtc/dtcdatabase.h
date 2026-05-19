#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

struct DtcEntry
{
    QString code;
    QString description;
};

/**
 * @brief Проста база DTC-кодів OBD-II.
 *
 * Очікується CSV-формат на кшталт:
 * Code;Description
 * P0300;Random/Multiple Cylinder Misfire Detected
 */
class DtcDatabase
{
public:
    DtcDatabase() = default;

    void loadBuiltin();
    bool loadFile(const QString &fileName, QString &error);

    const QVector<DtcEntry> &entries() const { return m_entries; }

    /// Пошук по коду/опису (fragment, case-insensitive).
    QVector<DtcEntry> search(const QString &text) const;

    bool isEmpty() const { return m_entries.isEmpty(); }

private:
    QChar detectDelimiter(const QString &line) const;
    int findCodeColumn(const QStringList &headers) const;
    int findDescColumn(const QStringList &headers, int codeCol) const;

private:
    QVector<DtcEntry> m_entries;
};
