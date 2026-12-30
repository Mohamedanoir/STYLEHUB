#ifndef CONVOYEUR_ARDUINO_H
#define CONVOYEUR_ARDUINO_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QTimer>
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>
#include <QDebug>

// Liaison série ArduinoConvoyeur <-> Qt + intégration métier (table Oracle ARTICLES).
//
// Protocole (une ligne texte par message, 9600 bauds) envoyé par le croquis ArduinoConvoyeur :
//   ID:12       l'ID article vient d'être validé au clavier (convoyeur démarre)
//   COUNT:5     5e article détecté pour cet ID (total de la session)
//   ALARM       aucun article depuis 7 s : buzzer + moteur arrêté
//   OK          l'alarme est terminée (un article est passé)
//   STOP        session terminée (touche D)
//
// Chaque COUNT ajoute les unités détectées à ARTICLES.QUANTITE_STOCK dans Oracle,
// même si aucune fenêtre n'est ouverte (écran de connexion compris).
class ArduinoConvoyeur : public QObject
{
    Q_OBJECT
public:     //méthodes de la classe ArduinoConvoyeur
    explicit ArduinoConvoyeur(QObject *parent = nullptr);
    ~ArduinoConvoyeur() override;

    int connect_arduino(); // permet de connecter le PC à ArduinoConvoyeur (0 = ok, 1 = ouverture impossible, -1 = carte absente)
    int close_arduino(); // permet de fermer la connexion
    int read_number_from_arduino();
    void write_to_arduino(const QString &d); // envoyer des données vers arduino
    QByteArray read_from_arduino();  //recevoir des données de la carte ArduinoConvoyeur
    QSerialPort* getserial();   // accesseur
    QString getarduino_port_name();

    // Intégration : lance la connexion et la reconnexion automatique (débranchement USB).
    void demarrer();

    bool estConnecte() const;

    // Surveillance côté Qt : si le compteur n'augmente pas pendant ce délai (8 s par défaut),
    // l'interface d'alerte s'affiche, sans dépendre d'un message ALARM de la carte.
    void definirDelaiSansArticle(int ms) { delaiSansArticle = ms; }
    int idCourant() const { return idArticle; }          // -1 si aucun ID saisi
    int totalCourant() const { return totalSession; }
    int stockCourant() const { return stockArticle; }    // -1 si article inconnu
    QString nomCourant() const { return nomArticle; }
    bool alarmeActive() const { return alarme; }

signals:
    void sessionDemarree(int id, const QString &nom, int stock, bool existe);
    void compteurMisAJour(int id, const QString &nom, int total, int stock);
    void alarmeDeclenchee(int id, const QString &nom);
    void alarmeArretee(int id);
    void sessionTerminee();
    void erreurIntegration(const QString &message);
    void connexionChangee(bool connecte, const QString &port);
    void donneesRecues(const QByteArray &brut);   // émis à chaque réception ; lisible via read_from_arduino()

private slots:
    void onReadyRead();
    void onErreurSerie(QSerialPort::SerialPortError erreur);
    void tenterConnexion();

private:
    void traiterLigne(const QString &ligne);
    void enregistrerCompteur(int total);
    void relancerSurveillance();      // (re)démarre le chronomètre « aucun article »
    void arreterSurveillance();
    void delaiDepasse();

    QSerialPort * serial; //Cet objet rassemble des informations (vitesse, bits de données, etc.)
    //et des fonctions (envoi, lecture de réception,…) sur ce qu’est une voie série pour ArduinoConvoyeur.
    static const quint16 arduino_uno_vendor_id=9025;
    static const quint16 arduino_uno_producy_id=67;
    QString arduino_port_name;
    bool arduino_is_available;
    QByteArray data;
    // contenant les données lues à partir d'ArduinoConvoyeur

    QByteArray tampon;          // octets reçus, en attente d'une fin de ligne
    QTimer *minuterieReconnexion = nullptr;
    QTimer *surveillance = nullptr;
    int delaiSansArticle = 8000;

    int idArticle = -1;
    QString nomArticle;
    bool articleExiste = false;
    int totalSession = 0;       // total annoncé par l'ArduinoConvoyeur
    int totalEnregistre = 0;    // part déjà ajoutée en base
    int stockArticle = -1;
    bool alarme = false;
};

#endif // CONVOYEUR_ARDUINO_H
