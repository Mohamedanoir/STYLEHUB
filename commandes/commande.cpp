#include "commande.h"
#include <QSqlError>
#include <QDebug>
#include <QSqlQuery>
#include <QSqlDatabase>
#include <QHash>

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

QString CommandeAnwer::idPourTable(const QString &id, const QString &table)
{
    static QHash<QString, bool> identifiantNumerique;
    const QString nomTable = table.trimmed().toUpper();
    if (!identifiantNumerique.contains(nomTable)) {
        QSqlQuery typeId(QSqlDatabase::database());
        typeId.prepare(QStringLiteral(
            "SELECT DATA_TYPE FROM USER_TAB_COLUMNS "
            "WHERE TABLE_NAME = ? AND COLUMN_NAME = 'ID_COMMANDE'"));
        typeId.addBindValue(nomTable);
        if (typeId.exec() && typeId.next()) {
            identifiantNumerique.insert(
                nomTable, typeId.value(0).toString().compare(QStringLiteral("NUMBER"), Qt::CaseInsensitive) == 0);
        } else {
            qWarning() << "Lecture du type de ID_COMMANDE pour" << nomTable
                       << ":" << typeId.lastError().text();
            return idOracle(id);
        }
    }

    return identifiantNumerique.value(nomTable) ? idOracle(id) : id.trimmed();
}

// CREATE : Ajouter une commande conforme au schéma Oracle
bool CommandeAnwer::enregistrerArticleCatalogue() const
{
    QSqlQuery liens;
    liens.prepare("SELECT COUNT(*), NVL(MAX(QUANTITE), 1), MIN(ID_ARTICLE) "
                  "FROM CONTENIR WHERE ID_COMMANDE=?");
    const QString idLien = idPourTable(idCommande, QStringLiteral("CONTENIR"));
    liens.addBindValue(idLien);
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
        liens.prepare("UPDATE CONTENIR SET ID_ARTICLE=? WHERE ID_COMMANDE=?");
    } else {
        liens.prepare("INSERT INTO CONTENIR (ID_COMMANDE, ID_ARTICLE, QUANTITE) "
                      "VALUES (?, ?, ?)");
        liens.addBindValue(idLien);
        liens.addBindValue(idArticleCatalogue);
        liens.addBindValue(quantiteExistante);
    }
    if (nombre == 1) {
        liens.addBindValue(idArticleCatalogue);
        liens.addBindValue(idLien);
    }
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
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, "
                  "(SELECT ID_CLIENT FROM CLIENTS WHERE UPPER(TRIM(ID_APP)) = ?))");

    query.addBindValue(idPourTable(idCommande, QStringLiteral("COMMANDES")));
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
    query.addBindValue(codeClient.trimmed().toUpper());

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
    query.prepare("DELETE FROM COMMANDES WHERE ID_COMMANDE = ?");
    query.addBindValue(idPourTable(id, QStringLiteral("COMMANDES")));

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
    query.prepare("UPDATE COMMANDES SET ID_CLIENT = (SELECT ID_CLIENT FROM CLIENTS WHERE UPPER(TRIM(ID_APP)) = ?), "
                  "DATE_COMMANDE = ?, DATE_LIVRAISON_ESTIMEE = ?, STATUT = ?, MONTANT_TOTAL = ?, "
                  "MODE_PAIEMENT = ?, ADRESSE_LIVRAISON = ?, LATITUDE = ?, LONGITUDE = ?, "
                  "ARTICLE = ?, TELEPHONE = ?, NOM_CONTACT = ? WHERE ID_COMMANDE = ?");

    query.addBindValue(codeClient.trimmed().toUpper());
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
    query.addBindValue(idPourTable(idCommande, QStringLiteral("COMMANDES")));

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
