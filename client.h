#ifndef CLIENT_H
#define CLIENT_H

#include <QString>
#include <QVector>

class Client {
public:
    QString id, nom, prenom, tel, email, adresse, type, date, remarques;


    bool ajouter() const;
    static QVector<Client> lister();
    bool modifier(const QString &ancienId) const;
    static bool supprimer(const QString &id);


    static QString erreurId(const QString &id);
    static QString erreurTel(const QString &tel);
    static QString erreurAdresse(const QString &adresse);


    static QString normaliserTel(const QString &tel);
    static QString normaliserAdresse(const QString &adresse);


    static bool idExiste(const QString &id, const QString &ignorerId = QString(),
                         bool *ok = nullptr);


    static QString derniereErreur();
    QString erreurModele() const;
};

#endif // CLIENT_H
