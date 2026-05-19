# ObdOfflineAnalyzer — фінальна збірка

Це **твій же бекап** без жодних змін Claude в VS Code. Усе працює — є робочий візуал з hero, плитками, шкалами, sidebar з кольоровою активною підсвіткою, реальним підключенням ELM327, CSV парсингом, DTC сканером, тестом 0-100, статистикою палива.

## Що НЕ робити

Не давай цей проєкт Claude в VS Code і не проси його "інтегрувати візуал". Він уже інтегрований. Тут немає що інтегрувати. Якщо щось не подобається — кажи **конкретно** що саме (один екран, один елемент), а не "поверни попередній візуал".

## Як збирати

**Залежності:**
- Qt 6 (з модулями `Core`, `Gui`, `Widgets`, `Charts`)
- CMake 3.16+
- C++17 компілятор (MSVC або MinGW на Windows; gcc/clang на Linux)
- Windows API (`windows.h`) — для serial-підключення до ELM327. На Linux треба переписати `obdconnection.cpp` під `QSerialPort`.

**Команди (Windows, PowerShell в корені проєкту):**

```powershell
mkdir build
cd build
cmake .. -G "Ninja"                     # або "Visual Studio 17 2022"
cmake --build . --config Release
.\ObdOfflineAnalyzer.exe
```

Або просто відкрий `CMakeLists.txt` у Qt Creator → налаштуй комплект з Qt 6 → Build → Run.

## Структура проєкту

```
ObdOfflineAnalyzer_FINAL/
├── CMakeLists.txt           ← Qt6, всі джерела підключені
├── main.cpp                 ← entry point, Fusion-стиль + темна палітра
├── resources.qrc            ← ресурси (CSV з кодами DTC)
├── obd-trouble-codes.csv    ← база DTC кодів
│
├── obdofflineanalyzer.{h,cpp,ui}    ← головне вікно (sidebar + header + stack)
│
├── homescreen.{h,cpp}       ← головна з hero + 6 плитками (TileButton)
├── dashboardpage.{h,cpp}    ← ArcGauge + MiniCard (живі шкали)
├── sensorpage.{h,cpp}       ← таблиця всіх PID
├── fuelstatspage.{h,cpp}    ← StatTile (миттєво / поїздка / за весь час)
├── dtcdatabase.{h,cpp,ui}   ← довідник DTC кодів
├── dtctimeline.{h,cpp,ui}   ← журнал DTC з CSV
│
├── sidenavitem.h            ← кнопка sidebar з анімованим індикатором
├── obdconnection.{h,cpp}    ← РЕАЛЬНЕ підключення до ELM327 (Windows API)
├── obdpids.h                ← список PID-ів (0x0C RPM, 0x0D Speed, ...)
├── analyzer.{h,cpp}         ← аналіз CSV
├── csvparser.{h,cpp,ui}     ← парсер CSV логів
```

## Поведінка коли OBD не підключений

Усі екрани **доступні**. На кожному є невелика плашка `OBD не підключено — підключіться через бічну панель`, і всі числові значення показують `—`. Як тільки натискаєш "Підключити" і ELM327 відповідає — плашка зникає, цифри заповнюються.

Цей бекап вже має правильну поведінку — нема blocking-overlay-я. Якщо Claude в VS Code тобі додавав full-screen "Очікування підключення" — це він зайвого додав, тут такого нема.

## Якщо щось не збирається

Найвірогідніше — у тебе старі обʼєктні файли. Видали `build/`:

```powershell
Remove-Item -Recurse -Force build
```

І збирай заново.

## Що далі

Цей проєкт уже дипломно готовий. Хочеш — захищай його як є. Якщо потрібні дрібні зміни — кажи мені конкретно:
- "хочу інший колір кнопки підключення"
- "на FuelStatsPage хочу графік історії розходу за останні 7 днів"
- "на Dashboard додай ще одну шкалу — Voltage"

Я зроблю патч одним файлом, ти просто заміниш.
