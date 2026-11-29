#include "connection.h"
#include <QMessageBox>
#include "mainwindow.h"
#include <QApplication>
#include <QInputDialog>
#include <QLineEdit>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("HighFashionWorkshop");
    app.setOrganizationName("FashioNova");

    bool ok = false;
    const QString username = QInputDialog::getText(
        nullptr, "Connexion Oracle", "Utilisateur Oracle :",
        QLineEdit::Normal, qEnvironmentVariable("FASHIONOVA_DB_USER", "aziz"), &ok).trimmed();
    if (!ok) return 0;
    if (username.isEmpty()) {
        QMessageBox::warning(nullptr, "Connexion Oracle", "Saisissez le nom d'utilisateur Oracle.");
        return 1;
    }

    const QString password = QInputDialog::getText(
        nullptr, "Connexion Oracle", "Mot de passe Oracle :",
        QLineEdit::Password, QString(), &ok);
    if (!ok) return 0;
    if (password.isEmpty()) {
        QMessageBox::warning(nullptr, "Connexion Oracle", "Le mot de passe ne peut pas être vide.");
        return 1;
    }

    Connection &c = Connection::createInstance();
    QString errorMessage;
    const bool test = c.createConnect(username, password, &errorMessage);

    if (!test) {
        QMessageBox::critical(nullptr, "Base de données",
                              "Connexion Oracle échouée :\n" + errorMessage);
        return 1;
    }

    MainWindow w;   // créée APRÈS la connexion : le constructeur lit la table CLIENTS
    w.show();
    return app.exec();
}
