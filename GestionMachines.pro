QT += core gui widgets sql svg
CONFIG += c++17
TEMPLATE = app
TARGET = GestionMachines

INCLUDEPATH += src forms

SOURCES += \
    src/machine.cpp \
    src/connection.cpp

HEADERS += \
    src/machine.h \
    src/connection.h

FORMS += \
    src/machine.ui \
    forms/mainwindow.ui \
    forms/detailsdialog.ui

RESOURCES += resources.qrc
# Communication USB avec Arduino
QT += serialport
SOURCES += src/arduino.cpp
HEADERS += src/arduino.h

DISTFILES += README.txt VALIDATION_S13.md BASE_COMMUNE.md oracle_schema.sql \
             arduino/README.md arduino/Test_lcd2/Test_lcd2.ino

DISTFILES += migration_photos_machines.sql PHOTOS.md

DISTFILES += tests/pdf_export_test.cpp tests/pdf_export_test.pro \
             tests/check_pdf_layout.py tests/README.md
