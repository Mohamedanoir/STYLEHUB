QT += core gui widgets sql printsupport
CONFIG += c++17
TEMPLATE = app
TARGET = Fashionova_Articles
msvc:QMAKE_CXXFLAGS += /utf-8
SOURCES += main.cpp articlesmodulewindow.cpp articlewidgets.cpp article.cpp connection.cpp modulepage.cpp
HEADERS += articlesmodulewindow.h articlewidgets.h article.h connection.h modulepage.h
FORMS += articlesmodulewindow.ui
INCLUDEPATH += $$PWD/..
RESOURCES += articlesresources.qrc




