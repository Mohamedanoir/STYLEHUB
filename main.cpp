#include "connection.h"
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

    // Carte Arduino (convoyeur) : démarrée une fois Oracle connecté, vivante pendant toute l'application.
    // Chaque article compté met à jour ARTICLES.QUANTITE_STOCK même sur l'écran de connexion.
    Arduino arduino;
    // Appels de write_to_arduino / read_from_arduino / read_number_from_arduino depuis main :
    QObject::connect(&arduino, &Arduino::connexionChangee, &app, [&arduino](bool connecte, const QString &) {
        if (connecte)
            arduino.write_to_arduino(QStringLiteral("STYLEHUB_QT_OK\n"));   // signale à la carte que Qt est prêt
    });
    QObject::connect(&arduino, &Arduino::donneesRecues, &app, [&arduino](const QByteArray &) {
        const QByteArray brut = arduino.read_from_arduino();         // dernier message reçu
        const int nombre = arduino.read_number_from_arduino();       // -1 si ce n'est pas un nombre (ID/ALARM...)
        qDebug() << "Reçu de l'Arduino :" << brut.trimmed() << "| nombre :" << nombre;
    });
    arduino.demarrer();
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
            fenetre.definirArduino(&arduino);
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
