#include "connection.h"
#include "convoyeurarduino.h"
#include "arduino.h"
#include "mainwindow.h"
#include "employes/src/logindialog.h"

#include <QApplication>
#include <QDebug>
#include <QInputDialog>
#include <QLineEdit>
#include <QSettings>
#include <QDir>
#include <QEventLoop>
#include <QFontDatabase>
#include <QMessageBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincrypt.h>
#include "arduino.h"
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QRegularExpression>
#include <QMessageBox>
#include "employes/src/employespage.h"
#endif

static QJsonObject identifiantsOracleLocaux()
{
#ifdef Q_OS_WIN
    QFile fichier(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                  + "/oracle.dpapi");
    if (!fichier.open(QIODevice::ReadOnly) || fichier.size() > 16384)
        return {};

    QByteArray contenu = fichier.readAll();
    DATA_BLOB chiffre{static_cast<DWORD>(contenu.size()),
                      reinterpret_cast<BYTE *>(contenu.data())};
    DATA_BLOB clair{};
    if (!CryptUnprotectData(&chiffre, nullptr, nullptr, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &clair))
        return {};

    const auto document = QJsonDocument::fromJson(
        QByteArray::fromRawData(reinterpret_cast<const char *>(clair.pbData), clair.cbData));
    SecureZeroMemory(clair.pbData, clair.cbData);
    LocalFree(clair.pbData);
    return document.object();
#else
    return {};
#endif
}


int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Arduino arduino;
    QObject::connect(
        &arduino, &Arduino::ligneRecue,
        &app, [](const QString &ligne) {
            qInfo().noquote() << "Arduino :" << ligne;

            // Traiter seulement les messages contenant un UID.
            static const QRegularExpression format(
                QStringLiteral(
                    "^UID:\\s*([0-9A-Fa-f]{8}|"
                    "[0-9A-Fa-f]{14}|[0-9A-Fa-f]{20})$"));

            const auto resultat = format.match(ligne);
            if (!resultat.hasMatch())
                return;

            const QString uid = resultat.captured(1).toUpper();

            // Traiter les cartes pendant une session ouverte.
            MainWindow *fenetre = nullptr;

            for (QWidget *widget : QApplication::topLevelWidgets()) {
                auto *candidate = qobject_cast<MainWindow *>(widget);

                if (candidate && candidate->isVisible()) {
                    fenetre = candidate;
                    break;
                }
            }

            if (!fenetre)
                return;

            // Notification sans bloquer la réception série.
            const auto notifier =
                [fenetre](const QString &texte, bool succes) {
                    auto *message = new QMessageBox(
                        succes ? QMessageBox::Information
                               : QMessageBox::Warning,
                        QStringLiteral("Présence RFID"),
                        texte,
                        QMessageBox::Ok,
                        fenetre);

                    message->setAttribute(Qt::WA_DeleteOnClose);
                    message->setTextFormat(Qt::PlainText);
                    message->setModal(false);
                    message->show();
                };

            QSqlDatabase db = QSqlDatabase::database(
                QSqlDatabase::defaultConnection, false);

            if (!db.isOpen() || !db.transaction()) {
                notifier("Connexion Oracle indisponible.", false);
                return;
            }

            QSqlQuery recherche(db);
            recherche.prepare(
                "SELECT ID_EMPLOYE, NOM_EMPLOYE, PRENOM_EMPLOYE "
                "FROM EMPLOYES "
                "WHERE UPPER(TRIM(CODE)) = ? "
                "FOR UPDATE NOWAIT");

            recherche.addBindValue(uid);

            if (!recherche.exec()) {
                const QString erreur = recherche.lastError().text();
                db.rollback();

                qWarning().noquote() << erreur;
                notifier(
                    "Impossible de vérifier la carte dans Oracle.\n"
                    "Vérifie la connexion et la colonne EMPLOYES.CODE.",
                    false);
                return;
            }

            if (!recherche.next()) {
                recherche.finish();
                db.rollback();

                notifier(
                    "Carte inconnue : aucun employé associé.",
                    false);
                return;
            }

            const qlonglong id =
                recherche.value(0).toLongLong();

            const QString nom =
                recherche.value(1).toString();

            const QString prenom =
                recherche.value(2).toString();

            // Refuser une association ambiguë.
            if (recherche.next()) {
                recherche.finish();
                db.rollback();

                notifier(
                    "Cette carte est associée à plusieurs employés.",
                    false);
                return;
            }

            recherche.finish();

            QSqlQuery modification(db);
            modification.prepare(
                "UPDATE EMPLOYES "
                "SET ETAT_PRESENCE = 'PRESENT' "
                "WHERE ID_EMPLOYE = ?");

           modification.addBindValue(QString::number(id));

            const bool execute = modification.exec();
            const qint64 lignes = modification.numRowsAffected();
            const QString erreur = modification.lastError().text();
            modification.finish();

            if (!execute || lignes != 1) {
                db.rollback();

                qWarning().noquote() << erreur;
                notifier(
                    "La présence n'a pas pu être enregistrée.",
                    false);
                return;
            }

            if (!db.commit()) {
                db.rollback();
                notifier(
                    "La validation de la présence a échoué.",
                    false);
                return;
            }

            // Actualiser immédiatement la liste des employés.
            for (auto *page :
                 fenetre->findChildren<EmployesPage *>()) {
                page->actualiser();
            }

            notifier(
                QStringLiteral("%1 %2 est présent.")
                    .arg(prenom, nom),
                true);
        });

    QString erreurArduino;

    if (arduino.ouvrir("COM3", &erreurArduino)) {
        qInfo() << "Arduino connecte sur COM3";
    } else {
        qWarning().noquote()
        << "Connexion Arduino impossible :" << erreurArduino;
    }
    app.setApplicationName("HighFashionWorkshop");
    app.setOrganizationName("FashioNova");

    QString username = qEnvironmentVariable("FASHIONOVA_DB_USER").trimmed();
    QString password = qEnvironmentVariable("FASHIONOVA_DB_PASSWORD");
    if (password.isEmpty()) {
        const QJsonObject identifiants = identifiantsOracleLocaux();
        const QString localUser = identifiants.value("user").toString().trimmed();
        if (username.isEmpty())
            username = localUser;
        if (!localUser.isEmpty() && localUser.compare(username, Qt::CaseInsensitive) == 0)
            password = identifiants.value("password").toString();
    }
    if (username.isEmpty()) username = QStringLiteral("fashionova_user");
    QSettings configuration;
    QString dsn = qEnvironmentVariable("FASHIONOVA_ORACLE_DSN").trimmed();
    if (dsn.isEmpty()) {
        bool accepte = false;
        dsn = QInputDialog::getText(nullptr, QObject::tr("Base Oracle commune"),
            QObject::tr("Nom de la source ODBC 64 bits :"), QLineEdit::Normal,
            configuration.value("oracle/dsn", "FASHIONOVA_XE").toString(), &accepte).trimmed();
        if (!accepte || dsn.isEmpty()) return 0;
    }
    if (password.isEmpty()) {
        bool accepte = false;
        password = QInputDialog::getText(nullptr, QObject::tr("Connexion Oracle commune"),
            QObject::tr("Mot de passe Oracle de %1 (source : %2) :").arg(username, dsn),
            QLineEdit::Password, QString(), &accepte);
        if (!accepte || password.isEmpty()) return 0;
    }
    QString erreurOracle;
    if (!Connection::createInstance().createConnect(username, password, &erreurOracle, dsn)) {
        QMessageBox::critical(nullptr, QObject::tr("Oracle indisponible"),
            QObject::tr("Source ODBC : %1\nCompte Oracle : %2\n\n%3").arg(dsn, username, erreurOracle));
        return 1;
    }
    configuration.setValue("oracle/dsn", dsn);

    // Carte ArduinoConvoyeur (convoyeur) : démarrée une fois Oracle connecté, vivante pendant toute l'application.
    // Chaque article compté met à jour ARTICLES.QUANTITE_STOCK même sur l'écran de connexion.
    ArduinoConvoyeur convoyeur;
    // Appels de write_to_arduino / read_from_arduino / read_number_from_arduino depuis main :
    QObject::connect(&convoyeur, &ArduinoConvoyeur::connexionChangee, &app, [&convoyeur](bool connecte, const QString &) {
        if (connecte)
            convoyeur.write_to_arduino(QStringLiteral("STYLEHUB_QT_OK\n"));   // signale à la carte que Qt est prêt
    });
    QObject::connect(&convoyeur, &ArduinoConvoyeur::donneesRecues, &app, [&convoyeur](const QByteArray &) {
        const QByteArray brut = convoyeur.read_from_arduino();         // dernier message reçu
        const int nombre = convoyeur.read_number_from_arduino();       // -1 si ce n'est pas un nombre (ID/ALARM...)
        qDebug() << "Reçu de l'ArduinoConvoyeur :" << brut.trimmed() << "| nombre :" << nombre;
    });
    convoyeur.demarrer();
    const QDir polices(":/employes/fonts");
    for (const auto &fichier : polices.entryList({"*.ttf"}, QDir::Files))
        QFontDatabase::addApplicationFont(polices.filePath(fichier));

    app.setQuitOnLastWindowClosed(false);
    bool seReconnecter;
    do {
        seReconnecter = false;
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) return 0;

        const Employe employe = login.employeConnecte();
        QString erreur;
        if (!Employe::changerPresence(employe.id, true, &erreur)) {
            QMessageBox::critical(nullptr, QObject::tr("Présence"), erreur);
            return 1;
        }

        {
            MainWindow fenetre;
            fenetre.definirSession(employe);
            fenetre.definirArduino(&convoyeur);
            QEventLoop session;
            QObject::connect(&app, &QApplication::lastWindowClosed, &session, &QEventLoop::quit);
            QObject::connect(&fenetre, &MainWindow::deconnexionDemandee, &session, [&] {
                seReconnecter = true;
                fenetre.close();
                session.quit();
            });
            fenetre.showMaximized();
            session.exec();
        }
        if (!Employe::changerPresence(employe.id, false, &erreur))
            QMessageBox::warning(nullptr, QObject::tr("Présence"), erreur);
    } while (seReconnecter);
    return 0;
}
