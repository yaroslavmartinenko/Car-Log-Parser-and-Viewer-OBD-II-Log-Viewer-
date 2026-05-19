# Car Log Parser and Viewer — OBD-II Log Viewer

Desktop application for real-time monitoring and offline analysis of OBD-II vehicle data. Built with Qt 6 and C++17.

## Features

**Live Dashboard**
- Circular arc gauges for RPM, Speed, and Coolant Temperature with colour-coded zones and redline
- Mini metric cards with sparkline history for Throttle, Load, MAF, and more
- Status strip: MAF, Voltage, Fuel Rate, Fuel Trim, Intake Temperature, Engine Load

**Fuel Statistics**
- Instant: flow rate (L/h), consumption (L/100 km), current speed, boost pressure
- Trip: total fuel consumed, distance, time, average consumption
- Lifetime: accumulated totals persisted between sessions
- Trip reset button; data saved automatically on exit

**Acceleration Test (0–100 km/h)**
- Real-time timer with live speedometer gauge
- Progress bar with split markers at 60, 100, 160 km/h
- Run history table
- CSV-based post-session compute

**Sensor Table**
- Full table of all received OBD-II PIDs with current values and units

**DTC Diagnostic Codes**
- Searchable database of OBD-II trouble codes loaded from the bundled CSV
- DTC timeline — log of codes from imported CSV files with timestamps

**CSV Log Analysis**
- Import CSV logs recorded by an ELM327 adapter
- Parse and display sensor history; compute acceleration from log data

## Requirements

- Qt 6 with modules: `Core`, `Gui`, `Widgets`, `Charts`
- CMake 3.16+
- C++17 compiler (MSVC or MinGW on Windows; GCC/Clang on Linux)
- Windows: `windows.h` (used for serial port connection to ELM327)
- Linux: `obdconnection.cpp` must be rewritten to use `QSerialPort`

## Build

```powershell
mkdir build
cd build
cmake .. -G "Ninja"
cmake --build . --config Release
.\ObdOfflineAnalyzer.exe
```

Or open `CMakeLists.txt` in Qt Creator, select a Qt 6 kit, and press Run.

The compiled binary is copied to `dist/` after each build.

## Project Structure

```
ObdOfflineAnalyzer_FINAL/
├── CMakeLists.txt
├── resources.qrc
├── resources/
│   └── obd-trouble-codes.csv       OBD-II DTC code database
└── src/
    ├── main.cpp                    Entry point (Fusion style + dark palette)
    ├── mainwindow/
    │   └── obdofflineanalyzer.*    Main window: sidebar, header, page stack
    ├── core/
    │   ├── obdconnection.*         ELM327 serial connection (Windows API)
    │   └── obdpids.h               OBD-II PID constants
    ├── pages/
    │   ├── homescreen.*            Home screen with status tiles
    │   ├── dashboardpage.*         Arc gauges + mini cards
    │   ├── sensorpage.*            Full PID table
    │   ├── fuelstatspage.*         Fuel statistics (instant / trip / lifetime)
    │   └── accelpage.*             0–100 km/h acceleration test
    ├── dtc/
    │   ├── dtcdatabase.*           DTC code database with CSV loader and search
    │   └── dtctimeline.*           DTC event log from imported CSV
    ├── analysis/
    │   ├── csvparser.*             CSV log importer
    │   └── analyzer.*             Log data analyser
    └── widgets/
        ├── barchart.*              Bar chart widget
        └── sidenavitem.h           Sidebar navigation button with animated indicator
```

## Behaviour Without OBD Connected

All screens are accessible at all times. A small banner reads *"OBD not connected — connect via the sidebar"* and all numeric values show `—`. Once an ELM327 adapter responds on the selected port the banner disappears and values populate in real time.
