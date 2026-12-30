#ifndef ALERTEARDUINO_H
#define ALERTEARDUINO_H

#include <QDateTime>
#include <QDialog>

class QLabel;
class QPushButton;
class QTableWidget;
class QTimer;
class QFrame;

// Fenêtre d'alerte du convoyeur : s'ouvre automatiquement quand le buzzer se déclenche
// (aucun article détecté depuis 7 s) et affiche l'article concerné, la durée de l'alarme
// et l'historique des alertes de la session. Elle passe en "résolue" quand un article repasse.
class AlerteArduino : public QDialog
{
    Q_OBJECT
public:
    explicit AlerteArduino(QWidget *parent = nullptr);

    void declencher(int idArticle, const QString &nom);   // alarme / buzzer actif
    void resoudre();                                      // un article est passé
    bool estActive() const { return active; }

signals:
    void voirArticleDemande(int idArticle);
    void fermee();                      // bouton Fermer : masque aussi la notification d'alerte

private:
    void actualiserDuree();
    void colorerEntete(bool rouge, bool resolue);

    QFrame *entete = nullptr;
    QLabel *icone = nullptr, *titre = nullptr, *sousTitre = nullptr;
    QLabel *lblArticle = nullptr, *lblNom = nullptr, *lblHeure = nullptr, *lblDuree = nullptr, *lblEtat = nullptr;
    QLabel *consigne = nullptr;
    QTableWidget *historique = nullptr;
    QPushButton *btnVoir = nullptr, *btnFermer = nullptr;
    QTimer *chrono = nullptr, *clignotement = nullptr, *fermetureAuto = nullptr;

    bool active = false, phase = false;
    int idCourant = -1;
    QDateTime debut;
};

#endif // ALERTEARDUINO_H
