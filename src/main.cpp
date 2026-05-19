#include "obdofflineanalyzer.h"

#include <QApplication>
#include <QPalette>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("OBD Offline Analyzer");
    a.setOrganizationName("KhNURE");

    QApplication::setStyle("Fusion");

    QPalette pal;
    pal.setColor(QPalette::Window,          QColor(30, 30, 46));
    pal.setColor(QPalette::WindowText,      QColor(205, 214, 244));
    pal.setColor(QPalette::Base,            QColor(24, 24, 37));
    pal.setColor(QPalette::AlternateBase,   QColor(36, 36, 54));
    pal.setColor(QPalette::ToolTipBase,     QColor(30, 30, 46));
    pal.setColor(QPalette::ToolTipText,     QColor(205, 214, 244));
    pal.setColor(QPalette::Text,            QColor(205, 214, 244));
    pal.setColor(QPalette::BrightText,      Qt::white);
    pal.setColor(QPalette::Button,          QColor(49, 50, 68));
    pal.setColor(QPalette::ButtonText,      QColor(205, 214, 244));
    pal.setColor(QPalette::Link,            QColor(137, 180, 250));
    pal.setColor(QPalette::Highlight,       QColor(137, 180, 250));
    pal.setColor(QPalette::HighlightedText, QColor(24, 24, 37));
    pal.setColor(QPalette::Disabled, QPalette::Text,       QColor(108, 112, 134));
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(108, 112, 134));
    pal.setColor(QPalette::Disabled, QPalette::WindowText, QColor(108, 112, 134));
    a.setPalette(pal);

    a.setFont(QFont("Segoe UI", 9));

    ObdOfflineAnalyzer w;
    w.show();
    return a.exec();
}
