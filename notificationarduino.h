#ifndef NOTIFICATIONARDUINO_H
#define NOTIFICATIONARDUINO_H

#include <QWidget>

class QFrame;
class QLabel;
class QTimer;

// Pile de notifications superposée à toute l'application (coin bas-droite) :
//  - carte "compteur" : ID saisi sur le clavier Arduino, nombre d'articles détectés, stock Oracle
//  - carte "alerte"   : problème avec l'article (alarme / buzzer), clignotante jusqu'à résolution
// Le widget est enfant de la fenêtre principale, donc visible sur tous les modules.
class NotificationsArduino : public QWidget
{
    Q_OBJECT
public:
    explicit NotificationsArduino(QWidget *parent);

    void afficherSession(int id, const QString &nom, int stock, bool existe);
    void afficherCompteur(int id, const QString &nom, int total, int stock);
    void afficherAlarme(int id, const QString &nom);
    void masquerAlarme();
    void masquerCompteur();
    void afficherInfo(const QString &message, bool erreur);   // message temporaire

protected:
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private:
    QFrame *creerCarte(QLabel *&titre, QLabel *&valeur, QLabel *&detail, QFrame *&carte);
    void actualiserAffichage();
    void repositionner();

    QFrame *carteCompteur = nullptr, *carteAlarme = nullptr, *carteInfo = nullptr;
    QLabel *cTitre = nullptr, *cValeur = nullptr, *cDetail = nullptr;
    QLabel *aTitre = nullptr, *aValeur = nullptr, *aDetail = nullptr;
    QLabel *iTitre = nullptr, *iValeur = nullptr, *iDetail = nullptr;
    QTimer *clignotement = nullptr, *minuterieInfo = nullptr, *flash = nullptr;
    bool phaseClignotement = false;
};

#endif // NOTIFICATIONARDUINO_H
