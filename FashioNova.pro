QT += core gui widgets sql multimedia

CONFIG += c++17

# dossier du projet : les vidéos images/*_validee.mp4 y sont lues directement
DEFINES += FASHIONOVA_SRC_DIR=\\\"$$PWD\\\"

TARGET = FashioNova
TEMPLATE = app

SOURCES += \
    main.cpp \
    connexion.cpp \
    maquette.cpp \
    statwidgets.cpp \
    icones.cpp \
    widgets.cpp \
    modulepage.cpp \
    mainwindow.cpp

HEADERS += \
    connexion.h \
    maquette.h \
    statwidgets.h \
    icones.h \
    widgets.h \
    modulepage.h \
    mainwindow.h

RESOURCES += resources.qrc

FORMS += \
    mainwindow.ui
