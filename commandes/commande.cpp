#include "commande.h"
#include <QSqlError>
#include <QDebug>
#include <QSqlQuery>
#include <QSqlDatabase>

CommandeAnwer::CommandeAnwer() {
    idCommande = "";
    codeClient = "";
    nomClient = "";
    dateCommande = QDate::currentDate();
    statut = "En cours";
    montant = 0.0;
    article = "";
    taille = "";
    quantite = 1;
    modePaiement = "Carte bancaire";
    adresseLivraison = "";
    latitude = 36.8065;
    longitude = 10.1815;
}

CommandeAnwer::CommandeAnwer(QString id, QString codeCli, QString nomCli, QDate dateCmd,
                   QString statut, double montant, QString article,
                   QString taille, int quantite, QString modePaiement,
                   QString adresse, double lat, double lng, QString telephone)
    : idCommande(id), codeClient(codeCli), nomClient(nomCli), dateCommande(dateCmd),
    statut(statut), montant(montant), article(article), taille(taille),
    quantite(quantite), modePaiement(modePaiement), adresseLivraison(adresse),
    latitude(lat), longitude(lng), telephone(telephone) {}

QString CommandeAnwer::idOracle(const QString &id)
{
    if (!id.startsWith("CMD-")) return id;
    bool valide = false;
    const auto numero = id.mid(4).toLongLong(&valide);
    return valide ? QString::number(numero) : id;
}

QString CommandeAnwer::idAffiche(const QString &id)
{
    bool numerique = false;
    const auto numero = id.toLongLong(&numerique);
    return numerique ? QString("CMD-%1").arg(numero, 3, 10, QChar('0')) : id;
}

// CREATE : Ajouter une commande conforme au schéma Oracle
bool CommandeAnwer::enregistrerArticleCatalogue() const
{
    QSqlQuery liens;
    liens.prepare("SELECT COUNT(*), NVL(MAX(QUANTITE), 1), MIN(ID_ARTICLE) "
                  "FROM CONTENIR WHERE ID_COMMANDE=:commande");
    liens.bindValue(":commande", idOracle(idCommande));
    if (!liens.exec() || !liens.next())
        return false;
    const int nombre = liens.value(0).toInt();
    const int quantiteExistante = liens.value(1).toInt();
    const QString articleExistant = liens.value(2).toString();
    liens.finish();
    if (nombre > 1)
        return false;
    if (nombre == 1 && articleExistant == idArticleCatalogue)
        return true;
    if (nombre == 1) {
        liens.prepare("UPDATE CONTENIR SET ID_ARTICLE=:article WHERE ID_COMMANDE=:commande");
    } else {
        liens.prepare("INSERT INTO CONTENIR (ID_COMMANDE, ID_ARTICLE, QUANTITE) "
                      "VALUES (:commande, :article, :quantite)");
        liens.bindValue(":quantite", quantiteExistante);
    }
    liens.bindValue(":commande", idOracle(idCommande));
    liens.bindValue(":article", idArticleCatalogue);
    return liens.exec() && liens.numRowsAffected() == 1;
}

bool CommandeAnwer::ajouter() {
    auto db = QSqlDatabase::database();
    if (!idArticleCatalogue.isEmpty() && !db.transaction())
        return false;
    QSqlQuery query;
    query.prepare("INSERT INTO COMMANDES (ID_COMMANDE, DATE_COMMANDE, DATE_LIVRAISON_ESTIMEE, "
                  "STATUT, MONTANT_TOTAL, ADRESSE_LIVRAISON, LATITUDE, LONGITUDE, "
                  "MODE_PAIEMENT, ARTICLE, TELEPHONE, NOM_CONTACT, ID_CLIENT) "
                  "VALUES (:id, :dateCmd, :dateLiv, :statut, :montant, :adresse, :lat, :lng, :modeP, :article, :tel, :nomContact, (SELECT ID_CLIENT FROM CLIENTS WHERE ID_APP = :idCli))");

    query.bindValue(":id", idOracle(idCommande));
    query.bindValue(":dateCmd", dateCommande);
    query.bindValue(":dateLiv", dateCommande.addDays(2));
    query.bindValue(":statut", statut);
    query.bindValue(":montant", montant);
    query.bindValue(":adresse", adresseLivraison);
    query.bindValue(":lat", latitude);
    query.bindValue(":lng", longitude);
    query.bindValue(":modeP", modePaiement.isEmpty() ? "Carte bancaire" : modePaiement);
    query.bindValue(":idCli", codeClient);
    query.bindValue(":article", article);
    query.bindValue(":tel", telephone);
    query.bindValue(":nomContact", nomClient);

    if (!query.exec()) {
        qDebug() << "Erreur ajout commande Oracle :" << query.lastError().text();
        if (!idArticleCatalogue.isEmpty()) db.rollback();
        return false;
    }
    if (!idArticleCatalogue.isEmpty() && (!enregistrerArticleCatalogue() || !db.commit())) {
        db.rollback();
        return false;
    }
    return true;
}

// READ : Modèle tabulaire pour les exports ou vues directes
QSqlQueryModel* CommandeAnwer::afficher() {
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT c.ID_COMMANDE, cl.ID_APP, COALESCE(c.NOM_CONTACT, TRIM(cl.NOM_CLIENT || ' ' || cl.PRENOM_CLIENT)) AS CLIENT, "
                    "c.ADRESSE_LIVRAISON, TO_CHAR(c.DATE_COMMANDE, 'DD/MM/YYYY') AS DATE_COMMANDE, "
                    "c.STATUT, c.MONTANT_TOTAL "
                    "FROM COMMANDES c JOIN CLIENTS cl ON c.ID_CLIENT = cl.ID_CLIENT "
                    "ORDER BY c.ID_COMMANDE ASC");

    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Code Client"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Nom Client"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Adresse"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Date"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Statut"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("Montant"));

    return model;
}

// DELETE : Supprimer une commande par son ID
bool CommandeAnwer::supprimer(QString id) {
    QSqlQuery query;
    query.prepare("DELETE FROM COMMANDES WHERE ID_COMMANDE = :id");
    query.bindValue(":id", idOracle(id));

    if (!query.exec()) {
        qDebug() << "Erreur suppression commande :" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

// UPDATE : Mettre à jour une commande existante
bool CommandeAnwer::modifier() {
    auto db = QSqlDatabase::database();
    if (!idArticleCatalogue.isEmpty() && !db.transaction())
        return false;
    QSqlQuery query;
    query.prepare("UPDATE COMMANDES SET ID_CLIENT = (SELECT ID_CLIENT FROM CLIENTS WHERE ID_APP = :idCli), "
                  "DATE_COMMANDE = :dateCmd, DATE_LIVRAISON_ESTIMEE = :dateLiv, STATUT = :statut, MONTANT_TOTAL = :montant, "
                  "MODE_PAIEMENT = :modePaiement, ADRESSE_LIVRAISON = :adresse, "
                  "LATITUDE = :lat, LONGITUDE = :lng, ARTICLE = :article, TELEPHONE = :tel, NOM_CONTACT = :nomContact "
                  "WHERE ID_COMMANDE = :id");

    query.bindValue(":id", idOracle(idCommande));
    query.bindValue(":idCli", codeClient);
    query.bindValue(":article", article);
    query.bindValue(":tel", telephone);
    query.bindValue(":nomContact", nomClient);
    query.bindValue(":dateCmd", dateCommande);
    query.bindValue(":statut", statut);
    query.bindValue(":montant", montant);
    query.bindValue(":modePaiement", modePaiement);
    query.bindValue(":dateLiv", dateCommande.addDays(2));
    query.bindValue(":adresse", adresseLivraison);
    query.bindValue(":lat", latitude);
    query.bindValue(":lng", longitude);

    if (!query.exec()) {
        qDebug() << "Erreur modification commande :" << query.lastError().text();
        if (!idArticleCatalogue.isEmpty()) db.rollback();
        return false;
    }
    const bool modifiee = query.numRowsAffected() > 0;
    if (!idArticleCatalogue.isEmpty() && (!modifiee || !enregistrerArticleCatalogue() || !db.commit())) {
        db.rollback();
        return false;
    }
    return modifiee;
}
