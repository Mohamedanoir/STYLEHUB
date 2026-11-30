#include "connexion.h"
#include "maquette.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>

Connexion &Connexion::instance()
{
    static Connexion unique;   // créée une seule fois
    return unique;
}

bool Connexion::creerConnexion()
{
    // Déjà ouverte ? (Singleton : on ne crée pas une deuxième connexion)
    if (QSqlDatabase::contains() && QSqlDatabase::database().isOpen())
        return true;

    QSqlDatabase db = QSqlDatabase::contains()
                          ? QSqlDatabase::database(QSqlDatabase::defaultConnection, false)
                          : QSqlDatabase::addDatabase("QODBC");
    db.setDatabaseName("Source_Projet2A");        // nom de la source ODBC (64 bits)
    const QString utilisateur = qEnvironmentVariable("FASHIONOVA_DB_USER").trimmed();
    const QString motDePasse = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
    if (utilisateur.isEmpty() || motDePasse.isEmpty()) {
        m_erreur = QStringLiteral("Configurez FASHIONOVA_DB_USER et FASHIONOVA_DB_PASSWORD.");
        return false;
    }
    db.setUserName(utilisateur);
    db.setPassword(motDePasse);

    if (!db.open()) {
        m_erreur = "Connexion Oracle impossible :\n" + db.lastError().text();
        qDebug() << m_erreur;
        return false;
    }
    qDebug() << "Connexion Oracle réussie !";

    // ID_EMPLOYE AVANT VIDEO dans SQL Developer (onglet Données) : fait automatiquement ici.
    mettreVideoApresEmploye();

    // Vérifier que MAQUETTES a bien toutes les colonnes utilisées par l'application
    QSqlQuery q(db);
    if (!q.exec("SELECT ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, "
                "TAILLE, LARGEUR, LONGUEUR, DESCRIPTION, VIDEO, ID_EMPLOYE "
                "FROM MAQUETTES WHERE 1 = 0")) {
        m_erreur = "La table MAQUETTES est introuvable ou incomplète :\n" + q.lastError().text();
        qDebug() << m_erreur;
        return false;
    }
    qDebug() << "Table MAQUETTES accessible !";

    // Colonne optionnelle NB_VUES (Top 5 des maquettes les plus consultées)
    QSqlQuery qVues(db);
    Maquette::setColonneVues(qVues.exec("SELECT NB_VUES FROM MAQUETTES WHERE 1 = 0"));
    qDebug() << "Colonne NB_VUES :" << (Maquette::colonneVues() ? "présente" : "absente (compteur en mémoire)");

    // Colonnes des mesures qui dépendent du type (Tour de cou, Tour de poitrine, Tour de taille,
    // Tour de hanches, Largeur d'épaules, Longueur de manche, Entrejambe, Tour de tête) :
    // si une colonne n'existe pas, elle est ajoutée à MAQUETTES (colonne vide : aucune donnée
    // n'est modifiée, aucune autre table n'est touchée). Même chose que la partie 7 du script SQL.
    QSet<QString> presentes;
    for (const MesureType &m : Maquette::mesuresPossibles()) {
        QSqlQuery test(db);
        if (test.exec("SELECT " + m.getColonne() + " FROM MAQUETTES WHERE 1 = 0")) {
            presentes.insert(m.getColonne());
            continue;
        }
        QSqlQuery ajout(db);
        if (ajout.exec("ALTER TABLE MAQUETTES ADD " + m.getColonne() + " NUMBER(6,2)")) {
            presentes.insert(m.getColonne());
            qDebug() << "Colonne ajoutée à MAQUETTES :" << m.getColonne();
        } else {
            qDebug() << "Impossible d'ajouter la colonne" << m.getColonne() << ":" << ajout.lastError().text();
        }
    }
    Maquette::setColonnesMesures(presentes);
    qDebug() << "Colonnes des mesures présentes :" << presentes.size() << "/" << Maquette::mesuresPossibles().size();

    return true;
}

// ============================================================================
//  ID_EMPLOYE AVANT VIDEO (onglet Données de SQL Developer), Oracle 11g et +
//  VIDEO est copiée dans une nouvelle colonne ajoutée à la FIN de la table,
//  l'ancienne est supprimée, puis la nouvelle est renommée VIDEO.
//  Les chemins des vidéos sont conservés. Rien n'est fait si l'ordre est déjà bon.
//  Requêtes simples une par une (pas de bloc PL/SQL) : chaque étape est vérifiée.
// ============================================================================
// Nombre Oracle lu via ODBC : peut arriver comme "11", "11.0" ou "11,0" (réglages français)
static int entierOracle(const QVariant &v)
{
    bool ok = false;
    double d = v.toDouble(&ok);
    if (!ok) d = v.toString().trimmed().replace(',', '.').toDouble(&ok);
    return ok ? qRound(d) : 0;
}

// Position de la colonne dans MAQUETTES (0 = absente) + son type SQL (ex : VARCHAR2(255))
static int numeroColonne(const QString &nom, QString *type = nullptr)
{
    QSqlQuery q;
    if (!q.exec("SELECT COLUMN_ID, DATA_TYPE, DATA_LENGTH, CHAR_LENGTH, CHAR_USED "
                "FROM USER_TAB_COLUMNS WHERE TABLE_NAME = 'MAQUETTES' AND COLUMN_NAME = '" + nom + "'")) {
        qDebug() << "Erreur lecture colonne" << nom << ":" << q.lastError().text();
        return -1;                                 // -1 = lecture impossible
    }
    if (!q.next())
        return 0;                                  // 0 = colonne absente
    if (type) {
        const QString t = q.value(1).toString().trimmed().toUpper();
        const QString lgOctets = QString::number(entierOracle(q.value(2)));
        const QString lgCar    = QString::number(entierOracle(q.value(3)));
        if (t == "VARCHAR2" || t == "CHAR")
            *type = t + "(" + (q.value(4).toString().trimmed() == "C" ? lgCar + " CHAR" : lgOctets) + ")";
        else if (t == "NVARCHAR2" || t == "NCHAR")
            *type = t + "(" + lgCar + ")";
        else
            *type = t;                                 // CLOB, ...
        if (type->contains("(0")) *type = "VARCHAR2(500)";   // sécurité : longueur illisible
    }
    return entierOracle(q.value(0));
}

static bool executer(const QString &sql, QString &erreur)
{
    QSqlQuery q;
    if (q.exec(sql)) {
        qDebug() << "OK :" << sql;
        return true;
    }
    erreur = sql + "\n" + q.lastError().text();
    qDebug() << "ERREUR :" << erreur;
    return false;
}

void Connexion::mettreVideoApresEmploye()
{
    QString erreur;
    QString typeVideo;
    int video = numeroColonne("VIDEO", &typeVideo);
    const int tmp = numeroColonne("VIDEO_TMP");
    const int emp = numeroColonne("ID_EMPLOYE");

    // Reprise si une ancienne tentative s'est arrêtée au milieu
    if (tmp > 0 && video == 0) {   // VIDEO_TMP seule : renommer
        if (executer("ALTER TABLE MAQUETTES RENAME COLUMN VIDEO_TMP TO VIDEO", erreur))
            qDebug() << "VIDEO réparée (VIDEO_TMP renommée).";
        else
            m_avertissement = erreur;
        return;
    }
    if (tmp > 0 && !executer("ALTER TABLE MAQUETTES DROP COLUMN VIDEO_TMP", erreur)) {
        m_avertissement = erreur;
        return;
    }

    if (video <= 0 || emp <= 0) {
        m_avertissement = QString("Lecture de l'ordre des colonnes impossible (VIDEO = %1, ID_EMPLOYE = %2).")
                              .arg(video).arg(emp);
        qDebug() << m_avertissement;
        return;
    }
    if (video > emp) {
        qDebug() << "Ordre des colonnes OK : ID_EMPLOYE (" << emp << ") est avant VIDEO (" << video << ").";
        return;
    }

    qDebug() << "VIDEO (" << video << ") est avant ID_EMPLOYE (" << emp << ") : déplacement de VIDEO à la fin...";
    if (executer("ALTER TABLE MAQUETTES ADD (VIDEO_TMP " + typeVideo + ")", erreur)
        && executer("UPDATE MAQUETTES SET VIDEO_TMP = VIDEO", erreur)
        && (QSqlDatabase::database().commit() || true)
        && executer("ALTER TABLE MAQUETTES DROP COLUMN VIDEO", erreur)
        && executer("ALTER TABLE MAQUETTES RENAME COLUMN VIDEO_TMP TO VIDEO", erreur)) {
        qDebug() << "TERMINÉ : ID_EMPLOYE est maintenant avant VIDEO (colonne" << numeroColonne("VIDEO") << ").";
        m_information = "La colonne VIDEO a été placée après ID_EMPLOYE dans la table MAQUETTES "
                        "(les vidéos sont conservées).\n\nDans SQL Developer : fermez l'onglet MAQUETTES, "
                        "clic droit sur Tables -> Actualiser, puis rouvrez MAQUETTES.";
        return;
    }

    m_avertissement = erreur;
    if (erreur.contains("ORA-00054"))
        m_avertissement += "\n\nLa table MAQUETTES est bloquée : faites COMMIT dans SQL Developer "
                           "(ou fermez SQL Developer), puis relancez l'application.";
}

void Connexion::fermerConnexion()
{
    QSqlDatabase db = QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
    if (db.isOpen())
        db.close();
}
