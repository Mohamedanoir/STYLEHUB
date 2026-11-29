#include "articlesmodulewindow.h"
#include "connection.h"
#include <QMessageBox>
int main(int argc,char*argv[]){
    QApplication a(argc,argv);
    // Forcer le thème clair (ignore le mode sombre de Windows)
    a.setStyle("Fusion");
    QPalette p;
    p.setColor(QPalette::Window,QColor("#f7f1e8"));
    p.setColor(QPalette::WindowText,QColor("#1d2a3a"));
    p.setColor(QPalette::Base,Qt::white);
    p.setColor(QPalette::AlternateBase,QColor("#fbf6ee"));
    p.setColor(QPalette::Text,QColor("#1d2a3a"));
    p.setColor(QPalette::PlaceholderText,QColor("#9aa3b0"));
    p.setColor(QPalette::Button,Qt::white);
    p.setColor(QPalette::ButtonText,QColor("#1d2a3a"));
    p.setColor(QPalette::ToolTipBase,Qt::white);
    p.setColor(QPalette::ToolTipText,QColor("#1d2a3a"));
    p.setColor(QPalette::Highlight,QColor("#d9a566"));
    p.setColor(QPalette::HighlightedText,QColor("#1d2a3a"));
    a.setPalette(p);
    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(nullptr, "Connexion Oracle impossible",
                             "La connexion FASHIONOVA_USER n'a pas pu être ouverte.\n\n" + c.lastError()
                             + "\n\nVérifiez que le DSN ODBC 'fashionnova' fonctionne et que le mot de passe est correct.");
        return 1;
    }

    ArticlesModuleWindow w;
    w.show();
    return a.exec();
}

