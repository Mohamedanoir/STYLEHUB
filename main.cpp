#include "mainwindow.h"
#include "connexion.h"

#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setStyle("Fusion");

    // Connexion Oracle (Singleton)
    if (!Connexion::instance().creerConnexion()) {
        QMessageBox::critical(nullptr, "Base de données Oracle",
                              Connexion::instance().derniereErreur());
        return -1;
    }

    if (!Connexion::instance().avertissement().isEmpty())
        QMessageBox::warning(nullptr, "Ordre des colonnes (ID_EMPLOYE / VIDEO)",
                             "La colonne VIDEO n'a pas pu être placée après ID_EMPLOYE :\n\n"
                             + Connexion::instance().avertissement());

    if (!Connexion::instance().information().isEmpty())
        QMessageBox::information(nullptr, "Ordre des colonnes (ID_EMPLOYE / VIDEO)",
                                 Connexion::instance().information());

    MainWindow w;
    w.showMaximized();
    return a.exec();
}
