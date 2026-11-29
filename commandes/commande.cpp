#include "commande.h"
#include <QSqlError>
#include <QDebug>
#include <QSqlQuery>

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
bool CommandeAnwer::ajouter() {
    QSqlQuery query;
    query.prepare("INSERT INTO COMMANDES (ID_COMMANDE, DATE_COMMANDE, DATE_LIVRAISON_ESTIMEE, "
                  "STATUT, MONTANT_TOTAL, ADRESSE_LIVRAISON, LATITUDE, LONGITUDE, "
                  "MODE_PAIEMENT, ARTICLE, TELEPHONE, NOM_CONTACT, ID_CLIENT) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, "
                  "(SELECT ID_CLIENT FROM CLIENTS WHERE ID_APP = ?))");

    query.addBindValue(idOracle(idCommande));
    query.addBindValue(dateCommande);
    query.addBindValue(dateCommande.addDays(2));
    query.addBindValue(statut);
    query.addBindValue(montant);
    query.addBindValue(adresseLivraison);
    query.addBindValue(latitude);
    query.addBindValue(longitude);
    query.addBindValue(modePaiement.isEmpty() ? "Carte bancaire" : modePaiement);
    query.addBindValue(article);
    query.addBindValue(telephone);
    query.addBindValue(nomClient);
    query.addBindValue(codeClient);

    if (!query.exec()) {
        qDebug() << "Erreur ajout commande Oracle :" << query.lastError().text();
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
    query.prepare("DELETE FROM COMMANDES WHERE ID_COMMANDE = ?");
    query.addBindValue(idOracle(id));

    if (!query.exec()) {
        qDebug() << "Erreur suppression commande :" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

// UPDATE : Mettre à jour une commande existante
bool CommandeAnwer::modifier() {
    QSqlQuery query;
    query.prepare("UPDATE COMMANDES SET ID_CLIENT = (SELECT ID_CLIENT FROM CLIENTS WHERE ID_APP = ?), "
                  "DATE_COMMANDE = ?, DATE_LIVRAISON_ESTIMEE = ?, STATUT = ?, MONTANT_TOTAL = ?, "
                  "MODE_PAIEMENT = ?, ADRESSE_LIVRAISON = ?, LATITUDE = ?, LONGITUDE = ?, "
                  "ARTICLE = ?, TELEPHONE = ?, NOM_CONTACT = ? WHERE ID_COMMANDE = ?");

    query.addBindValue(codeClient);
    query.addBindValue(dateCommande);
    query.addBindValue(dateCommande.addDays(2));
    query.addBindValue(statut);
    query.addBindValue(montant);
    query.addBindValue(modePaiement);
    query.addBindValue(adresseLivraison);
    query.addBindValue(latitude);
    query.addBindValue(longitude);
    query.addBindValue(article);
    query.addBindValue(telephone);
    query.addBindValue(nomClient);
    query.addBindValue(idOracle(idCommande));

    if (!query.exec()) {
        qDebug() << "Erreur modification commande :" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}
