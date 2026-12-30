#include "arduino.h"
#include "articles/article.h"

#include <QRegularExpression>

Arduino::Arduino(QObject *parent) : QObject(parent)
{
    data="";
    arduino_port_name="";
    arduino_is_available=false;
    serial=new QSerialPort(this);
    surveillance = new QTimer(this);
    surveillance->setSingleShot(true);
    connect(surveillance, &QTimer::timeout, this, &Arduino::delaiDepasse);
    connect(serial, &QSerialPort::readyRead, this, &Arduino::onReadyRead);
    connect(serial, &QSerialPort::errorOccurred, this, &Arduino::onErreurSerie);
}

Arduino::~Arduino()
{
    close_arduino();
}

QString Arduino::getarduino_port_name()
{
    return arduino_port_name;
}

QSerialPort *Arduino::getserial()
{
   return serial;
}

int Arduino::connect_arduino()
{
    if (serial->isOpen())
        return 0;

    arduino_is_available = false;
    arduino_port_name.clear();

    // 1) recherche du port sur lequel la carte Arduino est identifiée par son vendor/product id
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &serial_port_info : ports) {
        if (serial_port_info.hasVendorIdentifier() && serial_port_info.hasProductIdentifier()
            && serial_port_info.vendorIdentifier() == arduino_uno_vendor_id
            && serial_port_info.productIdentifier() == arduino_uno_producy_id) {
            arduino_is_available = true;
            arduino_port_name = serial_port_info.portName();
            break;
        }
    }
    // 2) repli : cartes compatibles / clones (CH340, FTDI...) reconnues par leur description
    if (!arduino_is_available) {
        for (const QSerialPortInfo &p : ports) {
            const QString texte = (p.description() + QLatin1Char(' ') + p.manufacturer()).toLower();
            if (texte.contains(QStringLiteral("arduino")) || texte.contains(QStringLiteral("ch340"))
                || texte.contains(QStringLiteral("usb serial")) || texte.contains(QStringLiteral("usb-serial"))
                || texte.contains(QStringLiteral("ftdi"))) {
                arduino_is_available = true;
                arduino_port_name = p.portName();
                break;
            }
        }
    }
    qDebug() << "arduino_port_name is :" << arduino_port_name;

    if (arduino_is_available) { // configuration de la communication ( débit...)
        serial->setPortName(arduino_port_name);
        serial->setBaudRate(QSerialPort::Baud9600); // doit être identique à Serial.begin(9600) du croquis
        serial->setDataBits(QSerialPort::Data8); //Longueur des données : 8 bits,
        serial->setParity(QSerialPort::NoParity); //1 bit de parité optionnel
        serial->setStopBits(QSerialPort::OneStop); //Nombre de bits de stop : 1
        serial->setFlowControl(QSerialPort::NoFlowControl);
        if (serial->open(QSerialPort::ReadWrite)) {
            tampon.clear();
            // l'ouverture du port redémarre la carte : toute session précédente est perdue
            const bool sessionPerdue = idArticle >= 0;
            idArticle = -1; totalSession = 0; totalEnregistre = 0; alarme = false;
            arreterSurveillance();
            if (sessionPerdue)
                emit sessionTerminee();
            emit connexionChangee(true, arduino_port_name);
            return 0;
        }
        qDebug() << "Ouverture impossible :" << serial->errorString();
        return 1;
    }
    return -1;
}

int Arduino::close_arduino()
{
    arreterSurveillance();
    if (serial->isOpen()) {
        serial->close();
        return 0;
    }
    return 1;
}

bool Arduino::estConnecte() const
{
    return serial->isOpen();
}

int Arduino::read_number_from_arduino() {
    // Nombre de la dernière ligne reçue (« COUNT:5 » ou « 5 » -> 5), sans consommer le tampon.
    const QList<QByteArray> lignes = data.split('\n');
    for (int i = lignes.size() - 1; i >= 0; --i) {
        QString l = QString::fromUtf8(lignes[i]).trimmed();
        if (l.isEmpty()) continue;
        l = l.section(QLatin1Char(':'), -1).trimmed();
        bool ok;
        const int number = l.toInt(&ok);
        if (ok) return number;
        break;
    }
    qDebug() << "Received data is not a valid number:" << data.trimmed();
    return -1;
}

QByteArray Arduino::read_from_arduino()
{
    // Renvoie le dernier bloc reçu. Ne vide plus le port : la lecture est faite par onReadyRead(),
    // on peut donc l'appeler depuis main.cpp sans perdre de messages.
    return data;
}

void Arduino::write_to_arduino(const QString &d)
{
    if (serial->isWritable()) {
        serial->write(d.toUtf8());
    } else {
        qDebug() << "Port série non ouvert en écriture";
    }
}

// ---------------------------------------------------------------------------
//  Intégration
// ---------------------------------------------------------------------------

void Arduino::demarrer()
{
    if (!minuterieReconnexion) {
        minuterieReconnexion = new QTimer(this);
        minuterieReconnexion->setInterval(3000);
        connect(minuterieReconnexion, &QTimer::timeout, this, &Arduino::tenterConnexion);
    }
    tenterConnexion();
    minuterieReconnexion->start();   // surveille aussi un débranchement USB
}

void Arduino::tenterConnexion()
{
    if (!serial->isOpen())
        connect_arduino();
}

void Arduino::onErreurSerie(QSerialPort::SerialPortError erreur)
{
    if (erreur == QSerialPort::ResourceError || erreur == QSerialPort::DeviceNotFoundError
        || erreur == QSerialPort::PermissionError) {
        const QString port = arduino_port_name;
        arreterSurveillance();
        if (serial->isOpen())
            serial->close();
        emit connexionChangee(false, port);   // la minuterie retentera la connexion
    }
}

void Arduino::onReadyRead()
{
    const QByteArray recu = serial->readAll();
    data = recu;                 // dernier bloc reçu, relu par read_from_arduino() sans rien consommer
    tampon.append(recu);
    emit donneesRecues(recu);
    int fin;
    while ((fin = tampon.indexOf('\n')) >= 0) {
        const QString ligne = QString::fromUtf8(tampon.left(fin)).trimmed();
        tampon.remove(0, fin + 1);
        if (!ligne.isEmpty())
            traiterLigne(ligne);
    }
    if (tampon.size() > 256)   // bruit sans fin de ligne
        tampon.clear();
}

void Arduino::traiterLigne(const QString &ligne)
{
    qDebug() << "Arduino >>" << ligne;
    static const QRegularExpression nombre(QStringLiteral("^\\d+$"));

    if (ligne.startsWith(QLatin1String("ID:"))) {
        bool ok = false;
        const int id = ligne.mid(3).trimmed().toInt(&ok);
        if (!ok || id <= 0) {
            emit erreurIntegration(tr("ID article invalide reçu de l'Arduino : %1").arg(ligne));
            return;
        }
        idArticle = id;
        totalSession = 0;
        totalEnregistre = 0;
        alarme = false;
        nomArticle.clear();
        stockArticle = -1;
        int stock = 0;
        articleExiste = Article::infosStock(id, &nomArticle, &stock);
        if (articleExiste)
            stockArticle = stock;
        emit sessionDemarree(id, nomArticle, stockArticle, articleExiste);
        relancerSurveillance();      // 8 s pour que le 1er article arrive
    }
    else if (ligne.startsWith(QLatin1String("COUNT:")) || nombre.match(ligne).hasMatch()) {
        // "COUNT:n" ou simplement "n" (ancien croquis)
        const QString valeur = ligne.startsWith(QLatin1String("COUNT:")) ? ligne.mid(6).trimmed() : ligne;
        bool ok = false;
        const int total = valeur.toInt(&ok);
        if (ok && total >= 0)
            enregistrerCompteur(total);
    }
    else if (ligne == QLatin1String("ALARM")) {
        if (!alarme) {              // l'Arduino répète ALARM : une seule notification
            alarme = true;
            emit alarmeDeclenchee(idArticle, nomArticle);
        }
    }
    else if (ligne == QLatin1String("OK")) {
        if (alarme) {
            alarme = false;
            emit alarmeArretee(idArticle);
        }
    }
    else if (ligne == QLatin1String("STOP")) {
        arreterSurveillance();
        const bool etaitEnAlarme = alarme;
        alarme = false;
        if (etaitEnAlarme)
            emit alarmeArretee(idArticle);
        idArticle = -1;
        totalSession = 0;
        totalEnregistre = 0;
        emit sessionTerminee();
    }
}

void Arduino::enregistrerCompteur(int total)
{
    // Le compteur n'avance que si le total augmente réellement
    if (total > totalSession || totalSession == 0 || total == 0)
        relancerSurveillance();
    if (idArticle < 0) {
        emit erreurIntegration(tr("Article détecté, mais aucun ID n'a été saisi sur le clavier."));
        return;
    }
    if (alarme) {                   // un article est passé : l'alarme est levée
        alarme = false;
        emit alarmeArretee(idArticle);
    }
    totalSession = total;

    // On ajoute seulement la différence avec ce qui est déjà en base : un message perdu
    // ou répété ne fausse jamais le stock.
    const int delta = total - totalEnregistre;
    if (delta > 0 && articleExiste) {
        QString erreur;
        if (Article::incrementerStock(idArticle, delta, &erreur)) {
            totalEnregistre = total;
        } else {
            emit erreurIntegration(tr("Mise à jour Oracle impossible pour l'article %1 : %2")
                                       .arg(idArticle).arg(erreur));
        }
    }
    if (!articleExiste) {
        // l'article a peut-être été créé depuis la dernière saisie de l'ID
        int stock = 0;
        articleExiste = Article::infosStock(idArticle, &nomArticle, &stock);
        if (articleExiste && delta > 0) {
            QString erreur;
            if (Article::incrementerStock(idArticle, delta, &erreur))
                totalEnregistre = total;
        }
        if (!articleExiste)
            emit erreurIntegration(tr("L'article %1 n'existe pas dans la table ARTICLES : stock non mis à jour.")
                                       .arg(idArticle));
    }
    int stock = 0;
    if (articleExiste && Article::infosStock(idArticle, &nomArticle, &stock))
        stockArticle = stock;
    emit compteurMisAJour(idArticle, nomArticle, totalSession, articleExiste ? stockArticle : -1);
}

// ---------------------------------------------------------------------------
//  Surveillance : aucun incrément du compteur pendant `delaiSansArticle` ms
// ---------------------------------------------------------------------------
void Arduino::relancerSurveillance()
{
    surveillance->start(delaiSansArticle);
}

void Arduino::arreterSurveillance()
{
    surveillance->stop();
}

void Arduino::delaiDepasse()
{
    if (!serial->isOpen() || alarme)
        return;                       // déjà en alerte (ALARM reçu de la carte) ou carte absente
    alarme = true;
    qDebug() << "Compteur inchangé depuis" << delaiSansArticle << "ms : alerte";
    emit alarmeDeclenchee(idArticle, nomArticle);
}
