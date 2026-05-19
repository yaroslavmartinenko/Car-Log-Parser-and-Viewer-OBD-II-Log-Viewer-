#include "dtcdatabase.h"

#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

static QStringList parseCsvLine(const QString &line)
{
    QStringList result;
    QString field;
    bool inQuotes = false;
    for (int i = 0; i < line.length(); ++i) {
        QChar c = line[i];
        if (inQuotes) {
            if (c == '"' && i + 1 < line.length() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else if (c == '"') {
                inQuotes = false;
            } else {
                field += c;
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ',') {
                result << field;
                field.clear();
            } else {
                field += c;
            }
        }
    }
    result << field;
    return result;
}

void DtcDatabase::loadBuiltin()
{
    m_entries.clear();
    QFile f(QStringLiteral(":/dtc/obd-trouble-codes.csv"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream in(&f);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        QStringList fields = parseCsvLine(line);
        if (fields.size() < 2) continue;
        const QString code = fields[0].trimmed().toUpper();
        const QString desc = fields[1].trimmed();
        if (code.isEmpty() || desc.isEmpty()) continue;
        m_entries.push_back({code, desc});
    }
}

QChar DtcDatabase::detectDelimiter(const QString &line) const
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

int DtcDatabase::findCodeColumn(const QStringList &headers) const
{
    for (int i = 0; i < headers.size(); ++i) {
        const QString h = headers.at(i).trimmed().toLower();
        if (h.contains("code") || h == "dtc")
            return i;
    }
    return (headers.size() > 0) ? 0 : -1;
}

int DtcDatabase::findDescColumn(const QStringList &headers, int codeCol) const
{
    for (int i = 0; i < headers.size(); ++i) {
        const QString h = headers.at(i).trimmed().toLower();
        if (h.contains("description") || h.contains("desc") || h.contains("meaning"))
            return i;
    }
    if (headers.size() > 1) {
        // якщо не знайшли — беремо другу колонку
        return (codeCol == 0 ? 1 : 0);
    }
    return -1;
}

bool DtcDatabase::loadFile(const QString &fileName, QString &error)
{
    m_entries.clear();
    error.clear();

    QFile f(fileName);
    if (!f.exists()) {
        error = QStringLiteral("Файл DTC не існує: %1").arg(fileName);
        return false;
    }
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = QStringLiteral("Не вдалося відкрити файл DTC: %1").arg(f.errorString());
        return false;
    }

    QTextStream in(&f);
    in.setAutoDetectUnicode(true);

    QString headerLine;
    while (!in.atEnd() && headerLine.trimmed().isEmpty()) {
        headerLine = in.readLine();
    }
    if (headerLine.trimmed().isEmpty()) {
        error = QStringLiteral("Файл DTC не містить заголовку.");
        return false;
    }

    QChar delim = detectDelimiter(headerLine);
    QStringList headers = headerLine.split(delim);

    int codeCol = findCodeColumn(headers);
    int descCol = findDescColumn(headers, codeCol);

    if (codeCol < 0 || descCol < 0) {
        // просто беремо перші дві колонки
        if (headers.size() < 2) {
            error = QStringLiteral("У файлі DTC замало колонок.");
            return false;
        }
        codeCol = 0;
        descCol = 1;
    }

    QRegularExpression dtcRegex("^[PBUC][0-9]{4}$", QRegularExpression::CaseInsensitiveOption);

    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.trimmed().isEmpty())
            continue;

        QStringList parts = line.split(delim);
        if (parts.size() <= codeCol)
            continue;

        QString code = parts.at(codeCol).trimmed();
        if (code.isEmpty())
            continue;

        // Якщо немає опису — просто пропускаємо
        QString desc;
        if (parts.size() > descCol)
            desc = parts.at(descCol).trimmed();

        if (desc.isEmpty())
            continue;

        // Можемо трохи почистити код (верхній регістр)
        code = code.toUpper();

        // Якщо формат не зовсім Pxxxx — все одно беремо, але regex можем використати для фільтра
        // Якщо хочеш — розкоментуй:
        // if (!dtcRegex.match(code).hasMatch()) continue;

        DtcEntry e;
        e.code = code;
        e.description = desc;
        m_entries.push_back(e);
    }

    if (m_entries.isEmpty()) {
        error = QStringLiteral("Не вдалося прочитати жодного коду DTC з файлу.");
        return false;
    }

    return true;
}

QVector<DtcEntry> DtcDatabase::search(const QString &text) const
{
    if (m_entries.isEmpty())
        return {};

    const QString t = text.trimmed();
    if (t.isEmpty())
        return m_entries;

    QVector<DtcEntry> result;
    const QString low = t.toLower();

    for (const DtcEntry &e : m_entries) {
        if (e.code.toLower().contains(low) ||
            e.description.toLower().contains(low))
        {
            result.push_back(e);
        }
    }
    return result;
}
