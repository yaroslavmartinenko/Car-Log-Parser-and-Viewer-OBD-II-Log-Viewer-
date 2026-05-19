cmake_minimum_required(VERSION 3.16)

project(ObdOfflineAnalyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Force MSVC to compile source as UTF-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Charts)

add_executable(ObdOfflineAnalyzer WIN32
    # Entry point
    src/main.cpp

    # Main window
    src/mainwindow/obdofflineanalyzer.cpp
    src/mainwindow/obdofflineanalyzer.h
    src/mainwindow/obdofflineanalyzer.ui

    # OBD core
    src/core/obdconnection.cpp
    src/core/obdconnection.h
    src/core/obdpids.h

    # Analysis
    src/analysis/csvparser.cpp
    src/analysis/csvparser.h
    src/analysis/analyzer.cpp
    src/analysis/analyzer.h

    # DTC
    src/dtc/dtcdatabase.cpp
    src/dtc/dtcdatabase.h
    src/dtc/dtcdatabase.ui
    src/dtc/dtctimeline.cpp
    src/dtc/dtctimeline.h
    src/dtc/dtctimeline.ui

    # Pages
    src/pages/homescreen.cpp
    src/pages/homescreen.h
    src/pages/sensorpage.cpp
    src/pages/sensorpage.h
    src/pages/dashboardpage.cpp
    src/pages/dashboardpage.h
    src/pages/fuelstatspage.cpp
    src/pages/fuelstatspage.h
    src/pages/accelpage.cpp
    src/pages/accelpage.h

    # Widgets
    src/widgets/barchart.cpp
    src/widgets/barchart.h
    src/widgets/sidenavitem.h

    # Resources
    resources.qrc
)

target_include_directories(ObdOfflineAnalyzer PRIVATE
    src
    src/mainwindow
    src/core
    src/analysis
    src/dtc
    src/pages
    src/widgets
)

target_link_libraries(ObdOfflineAnalyzer
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Charts
        advapi32
)

add_custom_command(TARGET ObdOfflineAnalyzer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/dist"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:ObdOfflineAnalyzer>"
        "${CMAKE_SOURCE_DIR}/dist/$<TARGET_FILE_NAME:ObdOfflineAnalyzer>"
)
