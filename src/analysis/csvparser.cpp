#include "csvparser.h"

#include <QFile>
#include <QTextStream>

CsvParser::CsvParser()
    : m_delimiter(',')
{
}

void CsvParser::clear()
{
    m_time.clear();
    m_signals.clear();
    m_headers.clear();
    m_delimiter = ',';
}

QChar CsvParser::detectDelimiter(const QString &headerLine) const
{
    int commaCount = headerLine.count(',');
    int semicolonCount = headerLine.count(';');

    if (semicolonCount > commaCount)
        return ';';
    else
        return ',';
}

bool CsvParser::loadFile(const QString &fileName, QString &error)
{
    clear();
    error.clear();

    QFile file(fileName);
    if (!file.exists()) {
        error = QStringLiteral("Файл не існує: %1").arg(fileName);
        return false;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = QStringLiteral("Не вдалося відкрити файл: %1").arg(file.errorString());
        return false;
    }

    QTextStream in(&file);
    // Qt 6: UTF-8 за замовчуванням

    // --- читаємо заголовок ---
    QString headerLine;
    while (!in.atEnd() && headerLine.trimmed().isEmpty()) {
        headerLine = in.readLine();
    }

    if (headerLine.trimmed().isEmpty()) {
        error = QStringLiteral("Файл не містить заголовків.");
        return false;
    }

    m_delimiter = detectDelimiter(headerLine);
    m_headers = headerLine.split(m_delimiter);

    if (m_headers.size() < 2) {
        error = QStringLiteral("У заголовку замало колонок (потрібно час + хоча б один параметр).");
        return false;
    }

    // ініціалізуємо сигнали (усі колонки, крім часу)
    for (int i = 1; i < m_headers.size(); ++i) {
        const QString name = m_headers.at(i).trimmed();
        if (!name.isEmpty() && !m_signals.contains(name)) {
            m_signals.insert(name, QVector<double>());
        }
    }

    // --- читаємо дані ---
    int rowIndex = 0;
    while (!in.atEnd()) {
        const QString line = in.readLine();

        if (line.trimmed().isEmpty())
            continue;

        parseDataLine(line, m_headers.size());
        ++rowIndex;
    }

    if (m_time.isEmpty()) {
        error = QStringLiteral("Не вдалося прочитати жодного валідного рядка даних.");
        return false;
    }

    return true;
}

bool CsvParser::parseDataLine(const QString &line, int expectedColumns)
{
    QStringList parts = line.split(m_delimiter);

    if (parts.size() < 2) {
        // менше 2 колонок — взагалі сміття
        return false;
    }

    // ---- час ----
    QString timeStr = parts.at(0).trimmed();
    double t = 0.0;

    if (!timeStr.isEmpty()) {
        // пробуємо розпарсити
        QString norm = timeStr;
        norm.replace(',', '.');      // раптом хтось використовує кому
        bool okTime = false;
        t = norm.toDouble(&okTime);

        if (!okTime) {
            // якщо не вийшло — беремо індекс як час (0,1,2,...)
            t = m_time.isEmpty() ? 0.0 : (m_time.last() + 1.0);
        }
    } else {
        // порожній час — теж по індексу
        t = m_time.isEmpty() ? 0.0 : (m_time.last() + 1.0);
    }

    m_time.push_back(t);

    // ---- інші колонки ----
    for (int i = 1; i < expectedColumns; ++i) {
        QString valueStr;
        if (i < parts.size())
            valueStr = parts.at(i).trimmed();

        valueStr.replace(',', '.');

        bool okVal = false;
        double val = valueStr.toDouble(&okVal);
        if (!okVal) {
            // якщо значення криве — ставимо 0, але рядок вважаємо валідним
            val = 0.0;
        }

        if (i < m_headers.size()) {
            const QString headerName = m_headers.at(i).trimmed();
            if (!headerName.isEmpty() && m_signals.contains(headerName)) {
                m_signals[headerName].push_back(val);
            }
        }
    }

    return true; // рядок вважаємо обробленим у будь-якому разі
}
