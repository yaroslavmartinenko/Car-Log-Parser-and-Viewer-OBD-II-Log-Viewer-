#include "dtctimeline.h"

#include <QFile>
#include <QTextStream>

QChar DtcTimeline::detectDelimiter(const QString &line) const
{
    int comma = line.count(',');
    int semicolon = line.count(';');
    int tab = line.count('\t');

    if (semicolon >= comma && semicolon >= tab)
        return ';';
    if (comma >= semicolon && comma >= tab)
        return ',';
    return '\t';
}

bool DtcTimeline::loadFile(const QString &fileName, QString &error)
{
    m_events.clear();
    error.clear();

    QFile f(fileName);
    if (!f.exists()) {
        error = QStringLiteral("Файл журналу DTC не існує: %1").arg(fileName);
        return false;
    }
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = QStringLiteral("Не вдалося відкрити файл журналу DTC: %1").arg(f.errorString());
        return false;
    }

    QTextStream in(&f);
    in.setAutoDetectUnicode(true);

    // читаємо заголовок
    QString headerLine;
    while (!in.atEnd() && headerLine.trimmed().isEmpty()) {
        headerLine = in.readLine();
    }
    if (headerLine.trimmed().isEmpty()) {
        error = QStringLiteral("Файл журналу DTC не містить заголовку.");
        return false;
    }

    QChar delim = detectDelimiter(headerLine);
    QStringList headers = headerLine.split(delim);

    int timeCol = -1;
    int codeCol = -1;
    for (int i = 0; i < headers.size(); ++i) {
        QString h = headers.at(i).trimmed().toLower();
        if (timeCol < 0 && (h.contains("time") || h.contains("(s)")))
            timeCol = i;
        if (codeCol < 0 && (h.contains("code") || h == "dtc"))
            codeCol = i;
    }
    if (timeCol < 0 && headers.size() > 0)
        timeCol = 0;
    if (codeCol < 0 && headers.size() > 1)
        codeCol = 1;

    if (timeCol < 0 || codeCol < 0) {
        error = QStringLiteral("Не вдалося знайти колонки часу та коду в журналі DTC.");
        return false;
    }

    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.trimmed().isEmpty())
            continue;

        QStringList parts = line.split(delim);
        if (parts.size() <= qMax(timeCol, codeCol))
            continue;

        QString timeStr = parts.at(timeCol).trimmed();
        QString codeStr = parts.at(codeCol).trimmed();

        if (timeStr.isEmpty() || codeStr.isEmpty())
            continue;

        timeStr.replace(',', '.');
        bool ok = false;
        double t = timeStr.toDouble(&ok);
        if (!ok)
            continue;

        DtcEvent ev;
        ev.time = t;
        ev.code = codeStr.toUpper();
        m_events.push_back(ev);
    }

    if (m_events.isEmpty()) {
        error = QStringLiteral("Журнал DTC не містить жодної валідної події.");
        return false;
    }

    return true;
}
