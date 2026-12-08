#include "employe.h"

#include <QSqlDatabase>

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QRegularExpression>

namespace {
QString diagnostic(const QSqlError &error)
{
    QStringList details;
    if (!error.nativeErrorCode().isEmpty())
        details << QStringLiteral("Code Oracle : ") + error.nativeErrorCode();
    if (!error.databaseText().isEmpty())
        details << QStringLiteral("Base : ") + error.databaseText();
    if (!error.driverText().isEmpty())
        details << QStringLiteral("Pilote : ") + error.driverText();
    return details.isEmpty() ? error.text() : details.join(QLatin1Char('\n'));
}
}

QString Employe::code() const
{
    return QString::number(id);
}

QString Employe::identifiantConnexion() const
{
    const auto normaliser = [](const QString &texte) {
        return texte.trimmed().toCaseFolded().normalized(QString::NormalizationForm_D)
            .remove(QRegularExpression(QStringLiteral("\\p{M}")))
            .replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
    };
    return QStringLiteral("%1.%2 251fsh%3")
        .arg(normaliser(nom), normaliser(prenom), QString::number(id).rightJustified(4, QLatin1Char('0')));
}

bool Employe::estAdministrateur(const QString &poste)
{
    const auto role = poste.simplified().toCaseFolded();
    return role == QStringLiteral("designer")
        || role == QStringLiteral("responsable commande")
        || role == QStringLiteral("responsable commandes")
        || role == QStringLiteral("responsable de commandes")
        || role == QStringLiteral("responsable des commandes")
        || role == QStringLiteral("administrateur");
}

bool Employe::preparerSchemaPresence(QString *erreur)
{
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM USER_TAB_COLUMNS "
        "WHERE TABLE_NAME='EMPLOYES' AND COLUMN_NAME='ETAT_PRESENCE'"));
    if (!query.exec() || !query.next()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }

    if (query.value(0).toInt() == 0) {
        QSqlQuery alter(QSqlDatabase::database());
        if (!alter.exec(QStringLiteral(
                "ALTER TABLE EMPLOYES ADD (ETAT_PRESENCE VARCHAR2(10) "
                "DEFAULT 'ABSENT' NOT NULL)"))) {
            if (erreur)
                *erreur = diagnostic(alter.lastError());
            return false;
        }
    }

    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM USER_CONSTRAINTS "
        "WHERE TABLE_NAME='EMPLOYES' AND CONSTRAINT_NAME='CK_EMP_PRESENCE'"));
    if (!query.exec() || !query.next()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }
    if (query.value(0).toInt() == 0) {
        QSqlQuery alter(QSqlDatabase::database());
        if (!alter.exec(QStringLiteral(
                "ALTER TABLE EMPLOYES ADD CONSTRAINT CK_EMP_PRESENCE "
                "CHECK (ETAT_PRESENCE IN ('PRESENT','ABSENT'))"))) {
            if (erreur)
                *erreur = diagnostic(alter.lastError());
            return false;
        }
    }
    return true;
}

bool Employe::preparerSchemaContrat(QString *erreur)
{
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM USER_TAB_COLUMNS "
        "WHERE TABLE_NAME='EMPLOYES' AND COLUMN_NAME='NB_TELECHARGEMENTS_CONTRAT'"));
    if (!query.exec() || !query.next()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }

    if (query.value(0).toInt() == 0) {
        QSqlQuery alter(QSqlDatabase::database());
        if (!alter.exec(QStringLiteral(
                "ALTER TABLE EMPLOYES ADD (NB_TELECHARGEMENTS_CONTRAT NUMBER(1) "
                "DEFAULT 0 NOT NULL)"))) {
            if (erreur)
                *erreur = diagnostic(alter.lastError());
            return false;
        }
    }

    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM USER_CONSTRAINTS "
        "WHERE TABLE_NAME='EMPLOYES' AND CONSTRAINT_NAME='CK_EMP_CONTRAT_DL'"));
    if (!query.exec() || !query.next()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }
    if (query.value(0).toInt() == 0) {
        QSqlQuery alter(QSqlDatabase::database());
        if (!alter.exec(QStringLiteral(
                "ALTER TABLE EMPLOYES ADD CONSTRAINT CK_EMP_CONTRAT_DL "
                "CHECK (NB_TELECHARGEMENTS_CONTRAT BETWEEN 0 AND 3)"))) {
            if (erreur)
                *erreur = diagnostic(alter.lastError());
            return false;
        }
    }
    return true;
}

bool Employe::enregistrerTelechargementContrat(qlonglong id,
                                               int *total,
                                               QString *erreur)
{
    if (id <= 0) {
        if (erreur)
            *erreur = QStringLiteral("Identifiant employé invalide.");
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery update(db);
    update.prepare(QStringLiteral(
        "UPDATE EMPLOYES SET NB_TELECHARGEMENTS_CONTRAT = "
        "NB_TELECHARGEMENTS_CONTRAT + 1 "
        "WHERE ID_Employe=%1 AND NB_TELECHARGEMENTS_CONTRAT < 3")
        .arg(QString::number(id)));
    if (!update.exec()) {
        if (erreur)
            *erreur = diagnostic(update.lastError());
        return false;
    }

    if (update.numRowsAffected() == 0) {
        QSqlQuery check(db);
        check.prepare(QStringLiteral(
            "SELECT NB_TELECHARGEMENTS_CONTRAT FROM EMPLOYES WHERE ID_Employe=%1")
            .arg(QString::number(id)));
        if (!check.exec() || !check.next()) {
            if (erreur)
                *erreur = check.lastError().isValid()
                    ? diagnostic(check.lastError())
                    : QStringLiteral("Aucun employé correspondant à cet identifiant.");
            return false;
        }
        if (erreur)
            *erreur = QStringLiteral("La limite de 3 téléchargements est atteinte pour cet employé.");
        if (total)
            *total = check.value(0).toInt();
        return false;
    }

    QSqlQuery check(db);
    check.prepare(QStringLiteral(
        "SELECT NB_TELECHARGEMENTS_CONTRAT FROM EMPLOYES WHERE ID_Employe=%1")
        .arg(QString::number(id)));
    if (!check.exec() || !check.next()) {
        if (erreur)
            *erreur = diagnostic(check.lastError());
        return false;
    }
    if (total)
        *total = check.value(0).toInt();
    return true;
}

bool Employe::authentifier(const QString &identifiant,
                           const QString &motDePasse,
                           Employe *employe,
                           QString *erreur)
{
    const QString saisie = identifiant.simplified().toCaseFolded();
    static const QRegularExpression formatCompose(QStringLiteral("^[a-z0-9-]+\\.[a-z0-9-]+ 251fsh([0-9]{4,})$"));
    const auto compose = formatCompose.match(saisie);
    QString numero = compose.hasMatch() ? compose.captured(1) : saisie.toUpper();
    if (numero.startsWith(QStringLiteral("EMP")))
        numero.remove(0, 3);

    bool idValide = false;
    const qlonglong id = numero.toLongLong(&idValide);
    if (!idValide || id <= 0 || motDePasse.isEmpty()) {
        if (erreur)
            *erreur = QStringLiteral("Saisissez votre identifiant de connexion et votre mot de passe.");
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(QStringLiteral(
        "SELECT ID_Employe, Nom_Employe, Prenom_Employe, Poste, Salaire, NULL, ETAT_PRESENCE, "
        "NB_TELECHARGEMENTS_CONTRAT "
        "FROM EMPLOYES WHERE ID_Employe=%1 AND Mot_de_passe=?")
        .arg(QString::number(id)));
    query.addBindValue(motDePasse);

    if (!query.exec()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }
    if (!query.next()) {
        if (erreur)
            *erreur = QStringLiteral("ID employé ou mot de passe incorrect.");
        return false;
    }
    if (compose.hasMatch()) {
        Employe compte;
        compte.id = id;
        compte.nom = query.value(1).toString();
        compte.prenom = query.value(2).toString();
        if (compte.identifiantConnexion() != saisie) {
            if (erreur)
                *erreur = QStringLiteral("Identifiant ou mot de passe incorrect.");
            return false;
        }
    }

    if (employe) {
        employe->id = query.value(0).toLongLong();
        employe->nom = query.value(1).toString();
        employe->prenom = query.value(2).toString();
        employe->poste = query.value(3).toString();
        employe->salaire = query.value(4).toDouble();
        employe->motDePasse = query.value(5).toString();
        employe->etatPresence = query.value(6).toString();
        employe->telechargementsContrat = query.value(7).toInt();
    }
    return true;
}

bool Employe::ajouter(QString *erreur)
{
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(QStringLiteral(
        "INSERT INTO EMPLOYES "
        "(ID_Employe, Nom_Employe, Prenom_Employe, Poste, Salaire, Mot_de_passe) "
        "VALUES (SEQ_EMPLOYES.NEXTVAL, ?, ?, ?, ?, ?)"));
    query.addBindValue(nom);
    query.addBindValue(prenom);
    query.addBindValue(poste);
    query.addBindValue(salaire);
    query.addBindValue(motDePasse);

    if (!query.exec()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }

    QSqlQuery idQuery(QSqlDatabase::database());
    if (idQuery.exec(QStringLiteral("SELECT SEQ_EMPLOYES.CURRVAL FROM DUAL")) && idQuery.next())
        id = idQuery.value(0).toLongLong();

    return true;
}

bool Employe::modifier(QString *erreur) const
{
    if (id <= 0) {
        if (erreur)
            *erreur = QStringLiteral("Identifiant employe invalide.");
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(QStringLiteral(
        "UPDATE EMPLOYES SET Nom_Employe=?, Prenom_Employe=?, "
        "Poste=?, Salaire=?, Mot_de_passe=NVL(?, Mot_de_passe) WHERE ID_Employe=%1")
        .arg(QString::number(id)));
    query.addBindValue(nom);
    query.addBindValue(prenom);
    query.addBindValue(poste);
    query.addBindValue(salaire);
    query.addBindValue(motDePasse);
    if (!query.exec()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }
    if (query.numRowsAffected() == 0) {
        if (erreur)
            *erreur = QStringLiteral("Aucun employé correspondant à cet identifiant.");
        return false;
    }
    return true;
}

bool Employe::supprimer(qlonglong id, QString *erreur)
{
    if (id <= 0) {
        if (erreur)
            *erreur = QStringLiteral("Identifiant employe invalide.");
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    // The ID comes from the selected database row and is an integer, so putting
    // its decimal representation directly in SQL avoids ODBC NUMBER bind issues.
    query.prepare(QStringLiteral("DELETE FROM EMPLOYES WHERE ID_Employe=%1")
                      .arg(QString::number(id)));

    if (!query.exec()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }
    if (query.numRowsAffected() == 0) {
        if (erreur)
            *erreur = QStringLiteral("Aucun employé correspondant à cet identifiant.");
        return false;
    }
    return true;
}

bool Employe::changerPresence(qlonglong id, bool present, QString *erreur)
{
    if (id <= 0) {
        if (erreur)
            *erreur = QStringLiteral("Identifiant employe invalide.");
        return false;
    }

    QSqlQuery query(QSqlDatabase::database());
    query.prepare(QStringLiteral("UPDATE EMPLOYES SET ETAT_PRESENCE=? WHERE ID_Employe=%1")
                      .arg(QString::number(id)));
    query.addBindValue(present ? QStringLiteral("PRESENT") : QStringLiteral("ABSENT"));
    if (!query.exec()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return false;
    }
    if (query.numRowsAffected() == 0) {
        if (erreur)
            *erreur = QStringLiteral("Aucun employe correspondant a cet identifiant.");
        return false;
    }
    return true;
}

QString Employe::naissancePourContrat() const
{
    QSqlQuery query(QSqlDatabase::database());
    if (!query.exec(QStringLiteral("SELECT TO_CHAR(DATE_NAISSANCE, 'DD/MM/YYYY') "
                                   "FROM EMPLOYES WHERE ID_EMPLOYE=%1").arg(id))
        || !query.next())
        return {};
    return query.value(0).toString();
}

QList<Employe> Employe::afficher(QString *erreur)
{
    QList<Employe> employes;
    QSqlQuery query(QSqlDatabase::database());
    query.prepare(QStringLiteral(
        "SELECT ID_Employe, Nom_Employe, Prenom_Employe, Poste, Salaire, NULL, ETAT_PRESENCE, "
        "NB_TELECHARGEMENTS_CONTRAT "
        "FROM EMPLOYES ORDER BY ID_Employe"));

    if (!query.exec()) {
        if (erreur)
            *erreur = diagnostic(query.lastError());
        return employes;
    }

    while (query.next()) {
        Employe e;
        e.id = query.value(0).toLongLong();
        e.nom = query.value(1).toString();
        e.prenom = query.value(2).toString();
        e.poste = query.value(3).toString();
        e.salaire = query.value(4).toDouble();
        e.motDePasse = query.value(5).toString();
        e.etatPresence = query.value(6).toString();
        e.telechargementsContrat = query.value(7).toInt();
        employes.append(e);
    }
    return employes;
}
