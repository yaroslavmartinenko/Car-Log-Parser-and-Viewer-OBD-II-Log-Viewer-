#pragma once
#include <QString>
#include <QVector>
#include <cstdint>

struct PidDef {
    uint8_t pid;
    QString name;
    QString unit;
    double  minVal;
    double  maxVal;
};

inline QVector<PidDef> standardPids()
{
    return {
        // ── Двигун ──
        {0x0C, "Engine RPM",          "rpm",   0,    8000},
        {0x04, "Engine Load",         "%",     0,    100 },
        {0x0E, "Timing Advance",      "\xC2\xB0",  -64,  63.5},
        // ── Швидкість / пробіг ──
        {0x0D, "Vehicle Speed",       "km/h",  0,    260 },
        {0x21, "Dist w/ MIL on",      "km",    0,    65535},
        {0x31, "Dist since cleared",  "km",    0,    65535},
        // ── Температури ──
        {0x05, "Coolant Temp",        "\xC2\xB0\x43", -40, 215},
        {0x0F, "Intake Air Temp",     "\xC2\xB0\x43", -40, 215},
        {0x46, "Ambient Temp",        "\xC2\xB0\x43", -40, 215},
        // ── Паливна система ──
        {0x2F, "Fuel Level",          "%",     0,    100 },
        {0x0A, "Fuel Pressure",       "kPa",   0,    765 },
        {0x22, "Fuel Rail Pressure",  "kPa",   0,    5177},
        {0x5E, "Fuel Rate",           "L/h",   0,    3276},
        // ── Повітря / наддув ──
        {0x10, "MAF Rate",            "g/s",   0,    655 },
        {0x0B, "MAP Pressure",        "kPa",   0,    255 },
        {0x33, "Baro Pressure",       "kPa",   0,    255 },
        // ── Дросель ──
        {0x11, "Throttle Pos",        "%",     0,    100 },
    };
}

inline double parsePidValue(uint8_t pid, const QByteArray &data)
{
    auto A = [&]() -> uint8_t { return data.size() > 0 ? static_cast<uint8_t>(data[0]) : 0; };
    auto B = [&]() -> uint8_t { return data.size() > 1 ? static_cast<uint8_t>(data[1]) : 0; };
    switch (pid) {
        case 0x0C: return (A() * 256.0 + B()) / 4.0;
        case 0x0D: return A();
        case 0x05: return A() - 40.0;
        case 0x04: return A() * 100.0 / 255.0;
        case 0x0F: return A() - 40.0;
        case 0x11: return A() * 100.0 / 255.0;
        case 0x2F: return A() * 100.0 / 255.0;
        case 0x0E: return A() / 2.0 - 64.0;
        case 0x10: return (A() * 256.0 + B()) / 100.0;
        case 0x0A: return A() * 3.0;
        case 0x0B: return A();
        case 0x22: return (A() * 256.0 + B()) * 0.079;
        case 0x21: return A() * 256.0 + B();
        case 0x31: return A() * 256.0 + B();
        case 0x33: return A();
        case 0x46: return A() - 40.0;
        case 0x5E: return (A() * 256.0 + B()) * 0.05;
        default:   return A();
    }
}

inline QString pidName(uint8_t pid)
{
    for (const PidDef &d : standardPids())
        if (d.pid == pid) return d.name;
    return QString("PID 0x%1").arg(pid, 2, 16, QChar('0')).toUpper();
}

inline QString pidUnit(uint8_t pid)
{
    for (const PidDef &d : standardPids())
        if (d.pid == pid) return d.unit;
    return "";
}
