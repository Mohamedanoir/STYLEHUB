QT += core gui widgets sql multimedia network printsupport

CONFIG += c++17
TEMPLATE = app
TARGET = FashioNova_Integration

# Source en UTF-8 (accents) pour MSVC.
msvc: QMAKE_CXXFLAGS += /utf-8

SOURCES += main.cpp \
           connection.cpp \
           client.cpp \
           mainwindow.cpp \
           statswidgets.cpp

HEADERS += mainwindow.h \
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
RESOURCES += maquettes/maquettes.qrc \
           maquettes/videos_chapeau_validee.qrc \
           maquettes/videos_chemise_homme_validee.qrc \
           maquettes/videos_jupe_validee.qrc \
           maquettes/videos_pantalon_validee.qrc \
           maquettes/videos_robe_validee.qrc \
           maquettes/videos_t_shirt_validee.qrc \
           maquettes/videos_veste_validee.qrc

SOURCES += commandes/commande.cpp \
           commandes/commandespage.cpp \
           commandes/cartecommandes.cpp

HEADERS += commandes/commande.h \
           commandes/commandespage.h \
           commandes/cartecommandes.h \
           commandes/AnimatedBotButton.h

RESOURCES += commandes/commandes.qrc

INCLUDEPATH += $$PWD/Fashionova_Articles_Integrated

SOURCES += Fashionova_Articles_Integrated/articlesmodulewindow.cpp \
           Fashionova_Articles_Integrated/article.cpp \
           Fashionova_Articles_Integrated/articlewidgets.cpp \
           Fashionova_Articles_Integrated/modulepage.cpp

HEADERS += Fashionova_Articles_Integrated/articlesmodulewindow.h \
           Fashionova_Articles_Integrated/article.h \
           Fashionova_Articles_Integrated/articlewidgets.h \
           Fashionova_Articles_Integrated/modulepage.h

FORMS += Fashionova_Articles_Integrated/articlesmodulewindow.ui
RESOURCES += Fashionova_Articles_Integrated/articlesresources.qrc

win32: LIBS += -lcrypt32

qtHaveModule(webenginewidgets) {
    QT += webenginewidgets
    DEFINES += FASHIONOVA_WEBENGINE
}


