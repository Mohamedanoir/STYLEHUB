#ifndef CONNEXION_H
#define CONNEXION_H

#include <QString>

// ============================================================================
//  Connexion à la base Oracle (QODBC, source ODBC "Source_Projet2A")
//  Patron Singleton : une seule connexion pour toute l'application.
//      Connexion::instance().creerConnexion();
// ============================================================================
class Connexion
{
public:
    static Connexion &instance();

    bool creerConnexion();
    void fermerConnexion();
    QString derniereErreur() const { return m_erreur; }
    // Message si la colonne VIDEO n'a pas pu être placée après ID_EMPLOYE (vide = OK)
    QString avertissement() const { return m_avertissement; }
    QString information() const { return m_information; }   // VIDEO déplacée avec succès

    Connexion(const Connexion &) = delete;
    Connexion &operator=(const Connexion &) = delete;

private:
    Connexion() = default;
    void mettreVideoApresEmploye();   // ID_EMPLOYE avant VIDEO dans SQL Developer
    QString m_erreur;
    QString m_avertissement;
    QString m_information;
};

#endif // CONNEXION_H
