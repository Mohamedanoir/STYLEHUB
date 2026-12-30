QT += widgets sql multimedia serialport

CONFIG += c++17
TEMPLATE = app
TARGET = HighFashionWorkshop

# Source en UTF-8 (accents) pour MSVC
msvc: QMAKE_CXXFLAGS += /utf-8

SOURCES += main.cpp \
           arduino.cpp \
           connection.cpp \
           client.cpp \
           mainwindow.cpp \
           statswidgets.cpp

HEADERS += mainwindow.h \
           arduino.h \
           connection.h \
           client.h \
           statswidgets.h

FORMS += mainwindow.ui

RESOURCES += resources.qrc

INCLUDEPATH += $$PWD/maquettes

SOURCES += maquettes/maquettespage.cpp \
           maquettes/maquette.cpp \
           maquettes/widgets.cpp \
           maquettes/statwidgets.cpp \
           maquettes/icones.cpp

HEADERS += maquettes/maquettespage.h \
           maquettes/maquette.h \
           maquettes/widgets.h \
           maquettes/statwidgets.h \
           maquettes/icones.h

FORMS += maquettes/maquettespage.ui
RESOURCES += maquettes/maquettes.qrc

win32: LIBS += -lcrypt32 -ladvapi32

QT += network printsupport
qtHaveModule(webenginewidgets) {
    QT += webenginewidgets
    DEFINES += FASHIONOVA_WEBENGINE
}
SOURCES += commandes/commande.cpp commandes/commandespage.cpp commandes/arduinoserial.cpp
HEADERS += commandes/commande.h commandes/commandespage.h commandes/arduinoserial.h commandes/AnimatedBotButton.h
RESOURCES += commandes/commandes.qrc

SOURCES += commandes/cartecommandes.cpp
HEADERS += commandes/cartecommandes.h

QT += pdf
SOURCES += employes/src/employe.cpp employes/src/employespage.cpp employes/src/logindialog.cpp \
           articles/article.cpp articles/articlespage.cpp articles/articleswidgets.cpp articles/modulepage.cpp
HEADERS += employes/src/employe.h employes/src/employespage.h employes/src/logindialog.h \
           articles/article.h articles/articlespage.h articles/articleswidgets.h articles/modulepage.h
FORMS += employes/src/logindialog.ui articles/articlespage.ui
RESOURCES += employes/employes.qrc articles/articles.qrc
SOURCES += employes/src/faceconnexion.cpp
HEADERS += employes/src/faceconnexion.h employes/src/contratcdd.h

# Gestion Machines : version locale metiers, CRUD, PDF et Oracle commun.
QT += svg
INCLUDEPATH += $$PWD/machines/src $$PWD/machines/forms
SOURCES += machines/src/machine.cpp machines/src/machinesconnection.cpp
HEADERS += machines/src/machine.h machines/src/machinesconnection.h
FORMS += machines/src/machine.ui machines/forms/machinesdetailsdialog.ui
RESOURCES += machines/machines.qrc

HEADERS += $$PWD/fashionovapdf.h
HEADERS += $$PWD/statistiquesstyle.h
SOURCES += convoyeurarduino.cpp notificationarduino.cpp alertearduino.cpp
HEADERS += convoyeurarduino.h notificationarduino.h alertearduino.h