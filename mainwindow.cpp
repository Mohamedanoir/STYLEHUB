#include "fashionovapdf.h"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "statswidgets.h"
#include "maquettes/maquettespage.h"
#include "commandes/commandespage.h"
#include "employes/src/employespage.h"
#include "articles/articlespage.h"
#include "articles/modulepage.h"
#include "machines/src/machine.h"
#include "arduino.h"
#include "notificationarduino.h"
#include "alertearduino.h"

#include <QColor>
#include <QShortcut>
#include <QDate>
#include <QDialog>
#include <QAbstractItemView>
#include <QFile>
#include <QGuiApplication>
#include <QLocale>
#include <QMap>
#include <QScreen>
#include <QTimer>
#include <QEvent>
#include <QFileDialog>
#include <QHeaderView>
#include <QMessageBox>
#include <QPair>
#include <QPdfWriter>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSignalBlocker>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStatusBar>
#include <QStringList>
#include <QTextDocument>
#include <algorithm>

namespace {

const QString kDateFmt = QStringLiteral("dd/MM/yyyy");
constexpr int kClientsPerPage = 6;

// couleur de fond / texte de la colonne « Statut »
QPair<QColor, QColor> statutColors(const QString &type)
{
    if (type == "VIP")     return qMakePair(QColor("#F3E3C3"), QColor("#A67C2E"));
    if (type == "Premium") return qMakePair(QColor("#C9E2F5"), QColor("#1A5A8A"));
    return qMakePair(QColor("#DBEAF7"), QColor("#2A6496"));
}

int typeRank(const QString &t)
{
    if (t == "VIP") return 0;
    if (t == "Premium") return 1;
    return 2;
}

// couleur de fond / texte du statut d'une commande
QPair<QColor, QColor> cmdColors(const QString &statut)
{
    if (statut == QString::fromUtf8("Livrée"))
        return qMakePair(QColor("#DDF1E4"), QColor("#1E7B3F"));
    if (statut == "En cours")
        return qMakePair(QColor("#DBEAF7"), QColor("#2A6496"));
    if (statut == "En attente")
        return qMakePair(QColor("#F3E3C3"), QColor("#A67C2E"));
    return qMakePair(QColor("#F8DDDD"), QColor("#B03A3A")); // Annulée
}

void ajouterLigneCommande(QTableWidget *table, const Commande &commande)
{
    bool numeroNumerique = false;
    commande.numero.toULongLong(&numeroNumerique);
    const QString numero = numeroNumerique ? "CMD-" + commande.numero : commande.numero;
    const QStringList valeurs = {numero, commande.date, commande.designation,
        QLocale(QLocale::French).toString(commande.montant, 'f', 2) + " DT", commande.statut};
    const int row = table->rowCount();
    table->insertRow(row);
    for (int col = 0; col < valeurs.size(); ++col) {
        auto *item = new QTableWidgetItem(valeurs[col].isEmpty() ? QStringLiteral("—") : valeurs[col]);
        item->setForeground(QColor("#0b2a4a"));
        if (col == 3)
            item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (col == 4) {
            const auto colors = cmdColors(commande.statut);
            item->setBackground(colors.first);
            item->setForeground(colors.second);
            item->setTextAlignment(Qt::AlignCenter);
        }
        table->setItem(row, col, item);
    }
}

// catégorie de vêtement déduite de la désignation d'une commande
QString categorieCommande(const QString &designation)
{
    const QString d = designation.toLower();
    if (d.contains(QString::fromUtf8("retouche"))) return QString::fromUtf8("Retouches");
    if (d.contains("robe"))    return "Robes";
    if (d.contains("abaya"))   return "Abayas";
    if (d.contains("costume") || d.contains("tailleur") || d.contains("veston"))
        return "Costumes & tailleurs";
    if (d.contains("chemise")) return "Chemises";
    if (d.contains("jupe"))    return "Jupes";
    if (d.contains("ensemble")) return "Ensembles";
    return "Autres";
}

QVector<Commande> lireCommandesClients()
{
    QSqlQuery query;
    query.setForwardOnly(true);
    const QString colonnes = "SELECT o.ID_COMMANDE, c.ID_APP, "
        "TO_CHAR(o.DATE_COMMANDE, 'DD/MM/YYYY'), o.STATUT, o.MONTANT_TOTAL, ";
    const QString clients = " FROM COMMANDES o JOIN CLIENTS c ON c.ID_CLIENT = o.ID_CLIENT ";
    if (!query.exec(colonnes + "COALESCE(a.NOM_ARTICLE, o.ARTICLE)" + clients
                    + "LEFT JOIN CONTENIR l ON l.ID_COMMANDE = o.ID_COMMANDE "
                      "LEFT JOIN ARTICLES a ON a.ID_ARTICLE = l.ID_ARTICLE "
                      "ORDER BY o.ID_COMMANDE, a.ID_ARTICLE")
        && !query.exec(colonnes + "a.NOM_ARTICLE" + clients
                       + "LEFT JOIN CONTENIR l ON l.ID_COMMANDE = o.ID_COMMANDE "
                         "LEFT JOIN ARTICLES a ON a.ID_ARTICLE = l.ID_ARTICLE "
                         "ORDER BY o.ID_COMMANDE, a.ID_ARTICLE")
        && !query.exec(colonnes + "NULL" + clients + "ORDER BY o.ID_COMMANDE")) {
        qWarning() << "Lecture de l'historique Clients :" << query.lastError().text();
        return {};
    }

    QVector<Commande> resultat;
    while (query.next()) {
        const QString numero = query.value(0).toString();
        const QString article = query.value(5).toString();
        if (resultat.isEmpty() || resultat.last().numero != numero) {
            resultat.append({numero, query.value(1).toString(), query.value(2).toString(),
                             article, query.value(3).toString(), query.value(4).toDouble()});
        } else if (!article.isEmpty()) {
            if (!resultat.last().designation.isEmpty())
                resultat.last().designation += QStringLiteral(", ");
            resultat.last().designation += article;
        }
    }
    return resultat;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->dateInscription->setMaximumDate(QDate::currentDate());
    ui->dateInscription->setDate(QDate::currentDate());

    // --- clients lus depuis la base Oracle (classe Client)
    const bool oracleConnecte = QSqlDatabase::database(QSqlDatabase::defaultConnection, false).isOpen();
    ui->btnAjouter->setEnabled(oracleConnecte);
    ui->btnModifier->setEnabled(oracleConnecte);
    ui->btnSupprimer->setEnabled(oracleConnecte);
    if (oracleConnecte)
        clients = Client::lister();

    if (oracleConnecte && clients.isEmpty() && !Client::derniereErreur().isEmpty()) {
        QTimer::singleShot(0, this, [this] {
            QMessageBox::critical(this, QString::fromUtf8("Lecture de la base Oracle"),
                QString::fromUtf8("La connexion à Oracle est établie, mais la table CLIENTS "
                                   "n'a pas pu être lue. Vérifiez la migration du schéma clients "
                                   "et les colonnes ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, "
                                   "EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION et REMARQUES.\n\nDétail : ")
                    + Client::derniereErreur());
        });
    }

    if (oracleConnecte)
        commandes = lireCommandesClients();

    {
        QHeaderView *ch = ui->tableCommandes->horizontalHeader();
        ch->setSectionResizeMode(QHeaderView::ResizeToContents);
        ch->setSectionResizeMode(2, QHeaderView::Stretch);
        ch->setStretchLastSection(false);
        ui->tableCommandes->verticalHeader()->setDefaultSectionSize(34);
        ui->tableCommandes->setStyleSheet(QStringLiteral(
            "QTableWidget { color: #0b2a4a; background-color: white; "
            "selection-color: #0b2a4a; selection-background-color: #efe3cf; }"));
    }
    connect(ui->comboStatutCmd, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshHistorique(); });
    // --- fenêtre adaptée à la taille de l'écran (évite de dépasser l'écran)
    if (QScreen *scr = QGuiApplication::primaryScreen()) {
        const QRect avail = scr->availableGeometry();
        resize(qMin(1540, avail.width() - 20), qMin(960, avail.height() - 20));
        move(avail.center() - rect().center());
    }

    // --- vérification des images intégrées (resources.qrc)
    QTimer::singleShot(0, this, [this] {
        const QStringList needed = {
            ":/images/sidebar.png", ":/images/banner.png", ":/images/logo.png",
            ":/icons/clients_off.png", ":/icons/clients_on.png"
        };
        QStringList missing;
        for (const QString &p : needed)
            if (!QFile::exists(p)) missing << p;
        if (!missing.isEmpty()) {
            QMessageBox::warning(this, "Images manquantes",
                "Les images ne sont pas intégrées au programme :\n" + missing.join("\n") +
                "\n\nVérifiez que les dossiers « images » et « icons » sont bien présents "
                "à côté de resources.qrc, puis :\nCompilation > Nettoyer tout, "
                "Exécuter qmake, puis Reconstruire.");
        }
    });

    QHeaderView *hh = ui->tableClients->horizontalHeader();
    hh->setSectionResizeMode(QHeaderView::Stretch);
    hh->setSectionResizeMode(0, QHeaderView::ResizeToContents); // ID
    hh->setSectionResizeMode(3, QHeaderView::ResizeToContents); // Téléphone
    hh->setSectionResizeMode(4, QHeaderView::ResizeToContents); // Date
    hh->setSectionResizeMode(6, QHeaderView::ResizeToContents); // Actions
    hh->setStretchLastSection(false);
    ui->tableClients->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableClients->setStyleSheet(QStringLiteral(
        "QTableWidget { color: #0b2a4a; background-color: white; "
        "selection-color: #0b2a4a; selection-background-color: #efe3cf; }"
        "QTableWidget::item:selected { color: #0b2a4a; background-color: #efe3cf; }"));
    hh->setMinimumHeight(44);
    ui->tableClients->verticalHeader()->setDefaultSectionSize(40);

    // --- aides à la saisie (le contrôle complet reste fait par valider())
    ui->editId->setMaxLength(6);                       // CL-001
    ui->editId->setPlaceholderText("CL-001");
    ui->editTel->setMaxLength(16);                     // +216 12 345 678 (15) + marge
    ui->editTel->setPlaceholderText("+216 12 345 678");
    ui->editTel->setValidator(new QRegularExpressionValidator(
        QRegularExpression("[+0-9 ]*"), ui->editTel)); // pas de lettres ni de symboles
    ui->editAdresse->setMaxLength(200);
    ui->editAdresse->setPlaceholderText(
        QString::fromUtf8("N°, rue, quartier, ville, code postal (ex : 12 Rue de la Liberté, Tunis 1000)"));

    // --- boutons du formulaire
    connect(ui->btnAjouter,   &QPushButton::clicked, this, &MainWindow::ajouter);
    connect(ui->btnModifier,  &QPushButton::clicked, this, &MainWindow::modifier);
    connect(ui->btnSupprimer, &QPushButton::clicked, this, &MainWindow::supprimer);
    connect(ui->btnReinit,    &QPushButton::clicked, this, &MainWindow::reinitialiser);
    connect(ui->btnExport,    &QPushButton::clicked, this, &MainWindow::exporterPdf);

    // --- recherche / tri / sélection
    connect(ui->searchListe,  &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(ui->searchGlobal, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(ui->comboTrier, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MainWindow::onFilterChanged);
    connect(ui->tableClients, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::remplirFormulaire);

    connect(ui->tableClients, &QTableWidget::cellClicked, this, [this](int, int column) {
        if (column == 6) remplirFormulaire();
    });
    connect(ui->tableClients, &QTableWidget::cellDoubleClicked, this, [this](int, int column) {
        if (column == 6) ui->editNom->setFocus();
    });
    const QList<QPushButton *> pages = {ui->btnPage1, ui->btnPage2, ui->btnPage3, ui->btnPage10};
    for (auto *bouton : pages) {
        bouton->setCheckable(true);
        connect(bouton, &QPushButton::clicked, this, [this, bouton] {
            changeClientPage(bouton->text().toInt());
        });
    }
    connect(ui->btnPagePrev, &QPushButton::clicked, this, [this] { changeClientPage(clientPage - 1); });
    connect(ui->btnPageNext, &QPushButton::clicked, this, [this] { changeClientPage(clientPage + 1); });
    ui->btnPageDots->setEnabled(false);

    // --- barre du haut
    connect(ui->btnNotif, &QPushButton::clicked, this, [this] {
        QMessageBox::information(this, "Notifications", "Vous avez 3 nouvelles notifications.");
    });

    // --- bannière : l'image remplit la largeur sans déformation
    bannerPix = QPixmap(":/images/banner.png");
    ui->bannerImage->installEventFilter(this);
    updateBanner();

    // --- statistiques dynamiques (dessinées en code, calculées depuis clients + commandes)
    statDonut     = new DonutCard(ui->statsPanel);
    statEvolution = new EvolutionCard(ui->statsPanel);
    statTop       = new TopCard(ui->statsPanel);
    connect(statTop, &TopCard::voirPlusDemande, this, [this] {
        QDialog dialog(this);
        dialog.setWindowTitle(QString::fromUtf8("Classement de fidélité des clients"));
        dialog.resize(560, 520);
        auto *layout = new QVBoxLayout(&dialog);
        auto *table = new QTableWidget(statTop->items().size(), 3, &dialog);
        table->setHorizontalHeaderLabels({"Rang", "Client", "Commandes"});
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        for (int i = 0; i < statTop->items().size(); ++i) {
            table->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(i, 1, new QTableWidgetItem(statTop->items()[i].first));
            table->setItem(i, 2, new QTableWidgetItem(QString::number(statTop->items()[i].second)));
        }
        layout->addWidget(table);
        dialog.exec();
    });
    ui->statsLayout->addWidget(statDonut,     378);
    ui->statsLayout->addWidget(statEvolution, 417);
    ui->statsLayout->addWidget(statTop,       384);
    ui->statsPanel->installEventFilter(this);
    updateStats();

    // --- navigation : chaque bouton ouvre sa page dans le QStackedWidget
    const QList<QPushButton *> navs = {
        ui->btnNavClients, ui->btnNavEmployes, ui->btnNavCommandes,
        ui->btnNavMaquettes, ui->btnNavMachines, ui->btnNavArticles
    };
    const QString titreClients = windowTitle();
    auto *vueClients = takeCentralWidget();
    vueClients->setStyleSheet(styleSheet());
    ui->sidebar->hide();
    ui->btnUser->setText(QStringLiteral("👤 Aziz Abboudi"));
    ui->btnUser->setStyleSheet("color:#082849; font-weight:700;");
    ui->btnMenu->setStyleSheet("color:#082849;");
    setStyleSheet(QString());

    auto *interfaceCommune = new QWidget(this);
    auto *disposition = new QVBoxLayout(interfaceCommune);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);

    auto *barreSession = new QWidget(interfaceCommune);
    barreSession->setStyleSheet(QStringLiteral("background:#F4EBDF;"));
    auto *actionsSession = new QHBoxLayout(barreSession);
    actionsSession->setContentsMargins(12, 6, 12, 6);
    actionsSession->addStretch();
    auto *deconnexion = new QPushButton(tr("Déconnexion"), barreSession);
    deconnexion->setToolTip(tr("Fermer la session et revenir à la connexion"));
    deconnexion->setStyleSheet(QStringLiteral(
        "QPushButton{background:#19283f;color:white;border:0;border-radius:6px;padding:7px 14px;}"
        "QPushButton:hover{background:#2f4564;}"
        "QPushButton:focus{border:1px solid #C89538;}"));
    actionsSession->addWidget(deconnexion);
    connect(deconnexion, &QPushButton::clicked, this, &MainWindow::deconnexionDemandee);
    disposition->addWidget(barreSession);

    auto *contenu = new QWidget(interfaceCommune);
    auto *dispositionModules = new QHBoxLayout(contenu);
    dispositionModules->setContentsMargins(0, 0, 0, 0);
    dispositionModules->setSpacing(0);
    disposition->addWidget(contenu, 1);
    auto *modules = new QStackedWidget(contenu);
    modules->setObjectName(QStringLiteral("modulesCommuns"));
    setCentralWidget(interfaceCommune);
    modules->addWidget(vueClients);

    auto *maquettes = new MaquettesPage(modules);
    auto *vueCommandes = new CommandesPage(modules);
    auto *navigation = vueCommandes->creerNavigation(contenu);
    dispositionModules->addWidget(navigation);
    dispositionModules->addWidget(modules, 1);
    const auto basculerNavigation = [navigation] { navigation->setVisible(!navigation->isVisible()); };
    connect(ui->btnMenu, &QPushButton::clicked, this, basculerNavigation);
    connect(maquettes, &MaquettesPage::basculerNavigationDemandee, this, basculerNavigation);
    connect(maquettes, &MaquettesPage::quitterDemandee, this, &MainWindow::deconnexionDemandee);
    connect(vueCommandes, &CommandesPage::basculerNavigationDemandee, this, basculerNavigation);
    modules->addWidget(maquettes);
    modules->addWidget(vueCommandes);
    vueEmployes = new EmployesPage(modules);
    auto *vueArticles = new ArticlesPage(modules);
    vueArticlesPage = vueArticles;
    modules->addWidget(vueEmployes);
    modules->addWidget(vueArticles);
    vueMachines = new MachinesModulePage(modules);
    modules->addWidget(vueMachines);
    connect(vueMachines, &MachinesModulePage::basculerNavigationDemandee, this, basculerNavigation);
    connect(vueMachines, &MachinesModulePage::deconnexionDemandee, this, &MainWindow::deconnexionDemandee);

    naviguerModule = [this, navs, vueCommandes, vueArticles, maquettes](int index, const QString &codeClient) {
        if (!modulesAutorises.contains(index))
            return;
        navs.at(index)->setChecked(true);
        vueCommandes->selectionnerNavigation(index);
        if (ui->stackPages->widget(index) == ui->pageClients)
            updateStats();
        else if (ui->stackPages->widget(index) == ui->pageCommandes)
            vueCommandes->afficherClients(codeClient);
        else if (ui->stackPages->widget(index) == ui->pageEmployes)
            vueEmployes->actualiser();
        else if (ui->stackPages->widget(index) == ui->pageMaquettes) {
            maquettes->rechargerEmployes();
            maquettes->actualiserArticlesAssocies();
            maquettes->rafraichirStatistiques();
        }
        else if (ui->stackPages->widget(index) == ui->pageArticles)
            vueArticles->actualiser();
        if (ui->stackPages->widget(index) == ui->pageMachines) {
            QString erreur;
            if (!MachinesDatabase::open(&erreur)) {
                QMessageBox::warning(this, tr("Préparation du module Machines"), erreur);
                vueCommandes->selectionnerNavigation(ui->stackPages->currentIndex());
                return;
            }
            vueMachines->actualiser();
        }
        ui->stackPages->setCurrentIndex(index);
    };
    const auto naviguer = [this](int index, const QString &codeClient = {}) {
        naviguerModule(index, codeClient);
    };
    for (int i = 0; i < navs.size(); ++i)
        connect(navs[i], &QPushButton::clicked, this, [naviguer, i] { naviguer(i); });
    connect(vueCommandes, &CommandesPage::navigationRequested, this, [naviguer](int i) { naviguer(i); });
    connect(vueEmployes, &EmployesPage::deconnexionDemandee, this, &MainWindow::deconnexionDemandee);
    connect(ui->btnVoirCommandes, &QPushButton::clicked, this,
            [this, naviguer] { naviguer(ui->stackPages->indexOf(ui->pageCommandes), selectedId()); });
    connect(vueCommandes, &CommandesPage::commandesModifiees, this, [this] {
        commandes = lireCommandesClients();
        refreshHistorique();
        updateStats();
    });
    connect(ui->stackPages, &QStackedWidget::currentChanged, this,
            [this, modules, vueClients, maquettes, vueCommandes, vueArticles, titreClients](int index) {
        const auto *page = ui->stackPages->widget(index);
        ui->btnUser->setVisible(page == ui->pageClients);
        if (page == ui->pageMaquettes) {
            modules->setCurrentWidget(maquettes);
            setWindowTitle(maquettes->windowTitle());
        } else if (page == ui->pageCommandes) {
            modules->setCurrentWidget(vueCommandes);
            setWindowTitle(vueCommandes->windowTitle());
        } else if (page == ui->pageEmployes) {
            modules->setCurrentWidget(vueEmployes);
            setWindowTitle(vueEmployes->windowTitle());
        } else if (page == ui->pageMachines) {
            modules->setCurrentWidget(vueMachines);
            setWindowTitle(vueMachines->windowTitle());
        } else if (page == ui->pageArticles) {
            modules->setCurrentWidget(vueArticles);
            setWindowTitle(vueArticles->windowTitle());
        } else {
            modules->setCurrentWidget(vueClients);
            setWindowTitle(titreClients);
        }
    });
    ui->btnNavClients->setChecked(true);
    ui->stackPages->setCurrentWidget(ui->pageClients);

    const auto premiersClients = sortedFiltered();
    refreshTable(premiersClients.isEmpty() ? QString() : premiersClients.first().id);
}

void MainWindow::definirSession(const Employe &employe)
{
    const QString role = employe.poste.simplified().toCaseFolded();
    const int clients = ui->stackPages->indexOf(ui->pageClients);
    const int employes = ui->stackPages->indexOf(ui->pageEmployes);
    const int commandes = ui->stackPages->indexOf(ui->pageCommandes);
    const int maquettes = ui->stackPages->indexOf(ui->pageMaquettes);
    const int machines = ui->stackPages->indexOf(ui->pageMachines);
    const int articles = ui->stackPages->indexOf(ui->pageArticles);

    int accueil = -1;
    if (Employe::estAdministrateur(role)) {
        modulesAutorises = {clients, employes, commandes, maquettes, machines, articles};
        accueil = role == QStringLiteral("designer") ? maquettes :
                  role == QStringLiteral("administrateur") ? clients : commandes;
    } else if (role == QStringLiteral("responsable rh")) {
        modulesAutorises = {employes, maquettes};
        accueil = employes;
    } else if (role == QStringLiteral("responsable client") || role == QStringLiteral("responsable clients")) {
        modulesAutorises = {clients};
        accueil = clients;
    } else if (role == QStringLiteral("responsable machine") || role == QStringLiteral("responsable machines")) {
        modulesAutorises = {machines};
        accueil = machines;
    } else if (role == QStringLiteral("responsable article") || role == QStringLiteral("responsable articles")) {
        modulesAutorises = {articles};
        accueil = articles;
    }
    if (auto *navigation = findChild<QWidget *>(QStringLiteral("navigationCommune"))) {
        for (auto *bouton : navigation->findChildren<QPushButton *>()) {
            const QVariant index = bouton->property("indexModule");
            if (index.isValid())
                bouton->setVisible(modulesAutorises.contains(index.toInt()));
        }
    }
    ui->btnVoirCommandes->setVisible(modulesAutorises.contains(commandes));
    ui->btnUser->setText(employe.prenom + QStringLiteral(" ") + employe.nom);
    if (accueil == machines) {
        QString erreur;
        if (!MachinesDatabase::open(&erreur)) {
            if (auto *modules = findChild<QStackedWidget *>(QStringLiteral("modulesCommuns")))
                modules->hide();
            QTimer::singleShot(0, this, [this, erreur] {
                QMessageBox::warning(this, tr("Préparation du module Machines"), erreur);
            });
            accueil = -1;
        }
    }
    if (accueil >= 0)
        naviguerModule(accueil, {});
    else if (auto *modules = findChild<QStackedWidget *>(QStringLiteral("modulesCommuns")))
        modules->hide();
    vueEmployes->definirSession(employe);
    vueMachines->definirUtilisateur(employe.prenom + QStringLiteral(" ") + employe.nom);
}

void MainWindow::definirArduino(Arduino *arduino)
{
    if (!arduino || !centralWidget())
        return;
    if (!notifArduino)
        notifArduino = new NotificationsArduino(centralWidget());
    auto *notif = notifArduino;
    if (!fenetreAlerte) {
        fenetreAlerte = new AlerteArduino(this);
        connect(fenetreAlerte, &AlerteArduino::voirArticleDemande, this, [this](int id) {
            const int articles = ui->stackPages->indexOf(ui->pageArticles);
            if (!modulesAutorises.contains(articles) || !naviguerModule) {
                QMessageBox::information(this, tr("Module Articles"),
                                         tr("Votre profil n'a pas accès au module Articles."));
                return;
            }
            naviguerModule(articles, {});
            if (vueArticlesPage && id >= 0)
                vueArticlesPage->selectionnerArticle(id);
            raise();
            activateWindow();
        });
    }
    auto *alerte = fenetreAlerte;
    connect(alerte, &AlerteArduino::fermee, notif, &NotificationsArduino::masquerAlarme, Qt::UniqueConnection);
    // Fenêtre d'alerte : s'ouvre quand le buzzer se déclenche, se résout quand un article repasse
    connect(arduino, &Arduino::alarmeDeclenchee, alerte, &AlerteArduino::declencher);
    connect(arduino, &Arduino::alarmeArretee, alerte, [alerte](int) { alerte->resoudre(); });
    connect(arduino, &Arduino::sessionTerminee, alerte, [alerte] { alerte->resoudre(); });

    connect(arduino, &Arduino::sessionDemarree, notif, &NotificationsArduino::afficherSession);
    connect(arduino, &Arduino::compteurMisAJour, this,
            [this, notif](int id, const QString &nom, int total, int stock) {
        notif->afficherCompteur(id, nom, total, stock);
        if (vueArticlesPage)
            vueArticlesPage->actualiserStock();    // le tableau Articles suit en direct
    });
    connect(arduino, &Arduino::alarmeDeclenchee, notif, &NotificationsArduino::afficherAlarme);
    connect(arduino, &Arduino::alarmeArretee, notif, [notif](int) { notif->masquerAlarme(); });
    connect(arduino, &Arduino::sessionTerminee, notif, [notif] {
        notif->masquerAlarme();
        notif->masquerCompteur();
    });
    connect(arduino, &Arduino::erreurIntegration, notif,
            [notif](const QString &message) { notif->afficherInfo(message, true); });
    connect(arduino, &Arduino::connexionChangee, notif, [notif](bool connecte, const QString &port) {
        notif->afficherInfo(connecte ? tr("Carte connectée sur %1").arg(port)
                                     : tr("Carte Arduino déconnectée (%1)").arg(port), !connecte);
    });

    // Simulation (sans carte) : F9 ouvre / résout l'alerte du convoyeur pour la voir à l'écran
    auto *simulation = new QShortcut(QKeySequence(Qt::Key_F9), this);
    simulation->setContext(Qt::ApplicationShortcut);
    connect(simulation, &QShortcut::activated, this, [this, alerte, notif] {
        if (alerte->estActive()) {
            alerte->resoudre();
            notif->masquerAlarme();
        } else {
            notif->afficherAlarme(1, tr("Test"));
            alerte->declencher(1, tr("Test (simulation F9)"));
        }
    });

    // La session Arduino a pu démarrer avant l'ouverture de cette fenêtre
    if (arduino->idCourant() >= 0) {
        notif->afficherCompteur(arduino->idCourant(), arduino->nomCourant(),
                                arduino->totalCourant(), arduino->stockCourant());
        if (arduino->alarmeActive()) {
            notif->afficherAlarme(arduino->idCourant(), arduino->nomCourant());
            alerte->declencher(arduino->idCourant(), arduino->nomCourant());
        }
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::Resize) {
        if (obj == ui->bannerImage)     updateBanner();
        else if (obj == ui->statsPanel) updateStatsLayout();
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::updateBanner()
{
    const QSize s = ui->bannerImage->size();
    if (bannerPix.isNull() || s.isEmpty()) return;
    // KeepAspectRatioByExpanding : toute la largeur, léger recadrage haut/bas
    ui->bannerImage->setPixmap(
        bannerPix.scaled(s, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
}

void MainWindow::updateStatsLayout()
{
    const int largeur = ui->statsPanel->width();
    const bool empiler = largeur < 930;
    ui->statsLayout->setDirection(empiler ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    const int hauteurCarte = qBound(230, largeur / 5, 290);
    const int hauteur = empiler ? 3 * hauteurCarte + 2 * ui->statsLayout->spacing() : hauteurCarte;
    if (ui->statsPanel->height() != hauteur)
        ui->statsPanel->setFixedHeight(hauteur);
}

void MainWindow::updateStats()
{
    if (!statDonut) return;
    const QString annulee = QString::fromUtf8("Annulée");

    // --- 1) répartition par type de client
    int nStd = 0, nVip = 0, nPrem = 0;
    for (const Client &c : clients) {
        if (c.type == "VIP") ++nVip;
        else if (c.type == "Premium") ++nPrem;
        else ++nStd;
    }
    statDonut->setData(nStd, nVip, nPrem);

    // commandes valides = non annulées et appartenant à un client existant
    QMap<QString, int> nbCmd;       // clientId -> nombre de commandes
    QMap<QString, double> depense;  // clientId -> total dépensé
    QVector<const Commande *> valides;
    for (const Commande &cmd : commandes) {
        if (cmd.statut == annulee || indexOfId(cmd.clientId) < 0) continue;
        valides.append(&cmd);
        nbCmd[cmd.clientId] += 1;
        depense[cmd.clientId] += cmd.montant;
    }

    // --- 2) dépenses des 6 derniers mois (jusqu'au mois de la dernière commande)
    QDate last;
    for (const Commande *cmd : valides) {
        const QDate d = QDate::fromString(cmd->date, kDateFmt);
        if (d.isValid() && (!last.isValid() || d > last)) last = d;
    }
    if (!last.isValid()) last = QDate::currentDate();
    const QDate firstOfLast(last.year(), last.month(), 1);

    static const char *mois[] = { "Jan", "Fév", "Mar", "Avr", "Mai", "Juin",
                                  "Juil", "Aoû", "Sep", "Oct", "Nov", "Déc" };
    QStringList labels;
    QVector<double> values(6, 0.0);
    QVector<QDate> starts;
    for (int i = 5; i >= 0; --i) {
        const QDate m = firstOfLast.addMonths(-i);
        starts.append(m);
        labels << QString::fromUtf8(mois[m.month() - 1]);
    }
    for (const Commande *cmd : valides) {
        const QDate d = QDate::fromString(cmd->date, kDateFmt);
        for (int i = 0; i < starts.size(); ++i)
            if (d.isValid() && d.year() == starts[i].year() && d.month() == starts[i].month())
                values[i] += cmd->montant;
    }
    statEvolution->setData(labels, values);

    // --- 3) classement complet : commandes puis montant dépensé, pour tous les clients
    QVector<QString> ids;
    for (const Client &cl : clients) ids.append(cl.id);
    std::sort(ids.begin(), ids.end(), [&](const QString &a, const QString &b) {
        if (nbCmd[a] != nbCmd[b]) return nbCmd[a] > nbCmd[b];
        if (depense[a] != depense[b]) return depense[a] > depense[b];
        return a < b;
    });
    QVector<QPair<QString, int>> top;
    for (const QString &id : ids) {
        const int idx = indexOfId(id);
        if (idx < 0) continue;
        const Client &cl = clients[idx];
        top.append(qMakePair(cl.prenom + " " + cl.nom + " (" + cl.id + ")", nbCmd[id]));
    }
    statTop->setData(top);

    updateStatsLayout();
}

// ------------------------------------------------------------------ utilitaires

void MainWindow::status(const QString &text)
{
    statusBar()->showMessage(text, 4000);
}

int MainWindow::selectedIndex() const
{
    const QModelIndexList rows = ui->tableClients->selectionModel()->selectedRows();
    return rows.isEmpty() ? -1 : rows.first().row();
}

QString MainWindow::selectedId() const
{
    const int i = selectedIndex();
    return (i >= 0 && i < view.size()) ? view[i].id : QString();
}

int MainWindow::indexOfId(const QString &id) const
{
    for (int i = 0; i < clients.size(); ++i)
        if (clients[i].id == id) return i;
    return -1;
}

QString MainWindow::nextId() const
{
    // format imposé : CL-001 (« CL- » + 3 chiffres)
    static const QRegularExpression re("^CL-(\\d{3})$");
    int maxNum = 0;
    for (const Client &c : clients) {
        const QRegularExpressionMatch m = re.match(c.id);
        if (m.hasMatch()) maxNum = qMax(maxNum, m.captured(1).toInt());
    }
    if (maxNum >= 999) return QString();   // plus d'identifiant libre
    return QString("CL-%1").arg(maxNum + 1, 3, 10, QChar('0'));
}

// ------------------------------------------------------------------ tableau

QVector<Client> MainWindow::sortedFiltered() const
{
    const QStringList terms = (ui->searchListe->text() + " " + ui->searchGlobal->text())
                                  .toLower().split(' ', Qt::SkipEmptyParts);
    QVector<Client> data;
    for (const Client &c : clients) {
        const QString hay = (c.id + " " + c.nom + " " + c.prenom + " " + c.tel + " "
                             + c.date + " " + c.type).toLower();
        bool ok = true;
        for (const QString &t : terms)
            if (!hay.contains(t)) { ok = false; break; }
        if (ok) data.append(c);
    }

    switch (ui->comboTrier->currentIndex()) {
    case 0: // date d'inscription
        std::sort(data.begin(), data.end(), [](const Client &a, const Client &b) {
            return QDate::fromString(a.date, kDateFmt) < QDate::fromString(b.date, kDateFmt);
        });
        break;
    case 1: // nom
        std::sort(data.begin(), data.end(), [](const Client &a, const Client &b) {
            return QString::localeAwareCompare(a.nom + a.prenom, b.nom + b.prenom) < 0;
        });
        break;
    default: // type de client
        std::sort(data.begin(), data.end(), [](const Client &a, const Client &b) {
            return typeRank(a.type) != typeRank(b.type) ? typeRank(a.type) < typeRank(b.type)
                                                         : a.nom < b.nom;
        });
    }
    return data;
}

void MainWindow::refreshTable(const QString &keepId)
{
    const auto filtres = sortedFiltered();
    const int totalPages = qMax(1, (int(filtres.size()) + kClientsPerPage - 1) / kClientsPerPage);
    for (int index = 0; !keepId.isEmpty() && index < filtres.size(); ++index) {
        if (filtres[index].id == keepId) {
            clientPage = index / kClientsPerPage + 1;
            break;
        }
    }

    clientPage = qBound(1, clientPage, totalPages);
    view = filtres.mid((clientPage - 1) * kClientsPerPage, kClientsPerPage);

    const int premiere = qBound(1, clientPage - 1, qMax(1, totalPages - 2));
    const QList<QPushButton *> pages = {ui->btnPage1, ui->btnPage2, ui->btnPage3};
    for (int i = 0; i < pages.size(); ++i) {
        const int numero = premiere + i;
        pages[i]->setText(QString::number(numero));
        pages[i]->setVisible(numero <= totalPages);
        pages[i]->setChecked(numero == clientPage);
    }
    ui->btnPage10->setText(QString::number(totalPages));
    ui->btnPage10->setVisible(premiere + 2 < totalPages);
    ui->btnPage10->setChecked(false);
    ui->btnPageDots->setVisible(premiere + 3 < totalPages);
    ui->btnPagePrev->setEnabled(clientPage > 1);
    ui->btnPageNext->setEnabled(clientPage < totalPages);

    {
        QSignalBlocker blocker(ui->tableClients);
        ui->tableClients->setRowCount(view.size());
        for (int r = 0; r < view.size(); ++r) {
            const Client &c = view[r];
            const QStringList cells = { c.id, c.nom, c.prenom, c.tel, c.date, c.type };
            for (int col = 0; col < cells.size(); ++col) {
                auto *item = new QTableWidgetItem(cells[col].isEmpty() ? QStringLiteral("—") : cells[col]);
                item->setForeground(QColor("#0b2a4a"));
                if (col == 5) {
                    const auto colors = statutColors(c.type);
                    item->setBackground(colors.first);
                    item->setForeground(colors.second);
                    item->setTextAlignment(Qt::AlignCenter);
                }
                ui->tableClients->setItem(r, col, item);
            }
            auto *actions = new QTableWidgetItem(QStringLiteral("👁  ✎"));
            actions->setForeground(QColor("#0b2a4a"));
            actions->setToolTip(QStringLiteral("Sélectionner ce client pour consulter ou modifier sa fiche"));
            actions->setTextAlignment(Qt::AlignCenter);
            ui->tableClients->setItem(r, 6, actions);
        }
    }

    bool found = false;
    for (int r = 0; r < view.size(); ++r) {
        if (view[r].id == keepId) {
            ui->tableClients->selectRow(r);
            found = true;
            break;
        }
    }
    if (!found) ui->tableClients->clearSelection();
    remplirFormulaire();
    updateStats();
}

void MainWindow::changeClientPage(int page)
{
    if (page == clientPage) {
        refreshTable(selectedId());
        return;
    }
    clientPage = page;
    refreshTable(QString());
    if (ui->tableClients->rowCount() > 0)
        ui->tableClients->selectRow(0);
}

void MainWindow::onFilterChanged()
{
    clientPage = 1;
    refreshTable(selectedId());
}

// ------------------------------------------------------------------ historique

void MainWindow::refreshHistorique()
{
    QTableWidget *t = ui->tableCommandes;
    t->setRowCount(0);

    const int idx = indexOfId(selectedId());
    ui->btnVoirCommandes->setEnabled(idx >= 0);
    if (idx < 0) {
        ui->groupHistorique->setTitle(QString::fromUtf8("🧾  Historique du client"));
        ui->lblNbCommandes->setText("Commandes : -");
        ui->lblTotalDepense->setText(QString::fromUtf8("Total dépensé : -"));
        ui->lblDerniereCommande->setText(QString::fromUtf8("Dernière commande : -"));
        ui->lblPremierAchat->setText("Premier achat : -");
        ui->lblPanierMoyen->setText("Panier moyen : -");
        ui->lblCmdEnCours->setText(QString::fromUtf8("En cours / attente : -"));
        ui->lblPreferences->setText(QString::fromUtf8("Préférences : -"));
        return;
    }
    const Client &cl = clients[idx];
    ui->groupHistorique->setTitle(
        QString::fromUtf8("🧾  Historique du client — ") + cl.prenom + " " + cl.nom);

    // commandes du client (plus récentes d'abord)
    QVector<Commande> all;
    for (const Commande &cmd : commandes)
        if (cmd.clientId == cl.id) all.append(cmd);
    std::sort(all.begin(), all.end(), [](const Commande &a, const Commande &b) {
        return QDate::fromString(a.date, kDateFmt) > QDate::fromString(b.date, kDateFmt);
    });

    // résumé : toutes les commandes, total hors commandes annulées
    double total = 0.0;
    for (const Commande &cmd : all)
        if (cmd.statut != QString::fromUtf8("Annulée")) total += cmd.montant;
    const QLocale fr(QLocale::French);
    ui->lblNbCommandes->setText(QString("Commandes : %1").arg(all.size()));
    ui->lblTotalDepense->setText(QString::fromUtf8("Total dépensé : ") + fr.toString(total, 'f', 2) + " DT");
    ui->lblDerniereCommande->setText(QString::fromUtf8("Dernière commande : ")
                                     + (all.isEmpty() ? QString("-") : all.first().date));

    // --- infos complémentaires (hors commandes annulées = vrais achats)
    const QString sAnnulee = QString::fromUtf8("Annulée");
    QDate premier;
    int nbAchats = 0, nbOuvertes = 0;
    QMap<QString, int> parCat;       // catégorie -> nombre de commandes
    QMap<QString, double> parCatMt;  // catégorie -> montant (départage les égalités)
    for (const Commande &cmd : all) {
        if (cmd.statut == sAnnulee) continue;
        ++nbAchats;
        const QDate d = QDate::fromString(cmd.date, kDateFmt);
        if (d.isValid() && (!premier.isValid() || d < premier)) premier = d;
        if (cmd.statut == "En cours" || cmd.statut == "En attente") ++nbOuvertes;
        const QString cat = categorieCommande(cmd.designation);
        if (cat != QString::fromUtf8("Retouches")) {
            parCat[cat] += 1;
            parCatMt[cat] += cmd.montant;
        }
    }
    ui->lblPremierAchat->setText("Premier achat : "
                                 + (premier.isValid() ? premier.toString(kDateFmt) : QString("-")));
    ui->lblPanierMoyen->setText("Panier moyen : "
                                + (nbAchats ? fr.toString(total / nbAchats, 'f', 2) + " DT" : QString("-")));
    ui->lblCmdEnCours->setText(QString::fromUtf8("En cours / attente : ") + QString::number(nbOuvertes));

    QStringList cats = parCat.keys();
    std::sort(cats.begin(), cats.end(), [&](const QString &a, const QString &b) {
        if (parCat[a] != parCat[b]) return parCat[a] > parCat[b];
        return parCatMt[a] > parCatMt[b];
    });
    QStringList prefs;
    for (int i = 0; i < cats.size() && i < 2; ++i)
        prefs << QString("%1 (%2)").arg(cats[i]).arg(parCat[cats[i]]);
    ui->lblPreferences->setText(QString::fromUtf8("Préférences : ")
                                + (prefs.isEmpty() ? QString("-") : prefs.join(" · ")));

    // tableau (filtré par statut)
    const bool filtre = ui->comboStatutCmd->currentIndex() > 0;
    const QString statut = ui->comboStatutCmd->currentText();
    for (const Commande &cmd : all) {
        if (filtre && cmd.statut != statut) continue;
        ajouterLigneCommande(t, cmd);
    }
}

// ------------------------------------------------------------------ formulaire

Client MainWindow::formData() const
{
    Client c;
    // simplified() : supprime les espaces inutiles (début, fin, doublons)
    c.id        = ui->editId->text().trimmed().toUpper();
    c.nom       = ui->editNom->text().simplified();
    c.prenom    = ui->editPrenom->text().simplified();
    c.tel       = Client::normaliserTel(ui->editTel->text());   // +216 12 345 678
    c.email     = ui->editEmail->text().trimmed();
    c.adresse   = Client::normaliserAdresse(ui->editAdresse->text());
    c.type      = ui->comboType->currentText();
    c.date      = ui->dateInscription->date().toString(kDateFmt);
    c.remarques = ui->editRemarques->toPlainText().trimmed();
    return c;
}

void MainWindow::remplirFormulaire()
{
    const int i = selectedIndex();
    if (i < 0 || i >= view.size()) { refreshHistorique(); return; }
    const Client &c = view[i];
    ui->editId->setText(c.id);
    ui->editNom->setText(c.nom);
    ui->editPrenom->setText(c.prenom);
    ui->editTel->setText(c.tel);
    ui->editEmail->setText(c.email);
    ui->editAdresse->setText(c.adresse);
    ui->comboType->setCurrentText(c.type);
    ui->dateInscription->setDate(QDate::fromString(c.date, kDateFmt));
    ui->editRemarques->setPlainText(c.remarques);
    refreshHistorique();
}

bool MainWindow::valider(const Client &c, const QString &ancienId)
{
    // petit utilitaire : message d'erreur + focus sur le champ fautif
    auto erreur = [this](const QString &titre, const QString &msg, QWidget *champ) {
        QMessageBox::warning(this, titre, msg);
        if (champ) {
            champ->setFocus();
            if (auto *le = qobject_cast<QLineEdit *>(champ)) le->selectAll();
        }
        return false;
    };

    const QDate dateInscription = QDate::fromString(c.date, kDateFmt);
    if (!dateInscription.isValid() || dateInscription > QDate::currentDate())
        return erreur(QString::fromUtf8("Date d'inscription invalide"),
                      QString::fromUtf8("La date d'inscription ne peut pas être postérieure à aujourd'hui."),
                      ui->dateInscription);

    // --- 1) champs obligatoires : on liste précisément tous les champs manquants
    //     (coordonnées comprises : téléphone, email, adresse)
    struct Obligatoire { QString libelle; bool vide; QWidget *champ; };
    const QVector<Obligatoire> obligatoires = {
        { QString::fromUtf8("ID Client"),  c.id.isEmpty(),      ui->editId },
        { QString::fromUtf8("Nom"),        c.nom.isEmpty(),     ui->editNom },
        { QString::fromUtf8("Prénom"),     c.prenom.isEmpty(),  ui->editPrenom },
        { QString::fromUtf8("Téléphone"),  ui->editTel->text().trimmed().isEmpty(), ui->editTel },
        { QString::fromUtf8("Email"),      c.email.isEmpty(),   ui->editEmail },
        { QString::fromUtf8("Adresse"),    c.adresse.isEmpty(), ui->editAdresse },
    };
    QStringList manquants;
    QWidget *premier = nullptr;
    for (const Obligatoire &o : obligatoires) {
        if (!o.vide) continue;
        manquants << QString::fromUtf8("  • ") + o.libelle;
        if (!premier) premier = o.champ;
    }
    if (!manquants.isEmpty()) {
        const QString msg = manquants.size() == 1
            ? QString::fromUtf8("Le champ obligatoire suivant n'est pas renseigné :\n\n")
                  + manquants.join("\n")
                  + QString::fromUtf8("\n\nVeuillez le compléter avant de continuer.")
            : QString::fromUtf8("Les champs obligatoires suivants ne sont pas renseignés :\n\n")
                  + manquants.join("\n")
                  + QString::fromUtf8("\n\nVeuillez les compléter avant de continuer.");
        return erreur(QString::fromUtf8("Champ(s) manquant(s)"), msg, premier);
    }

    // --- 2) identifiant : format CL-001
    const QString eId = Client::erreurId(c.id);
    if (!eId.isEmpty())
        return erreur(QString::fromUtf8("Identifiant invalide"), eId, ui->editId);

    // --- 3) nom / prénom : lettres uniquement (accents autorisés), espaces, tiret, apostrophe
    static const QRegularExpression reNom(
        QString::fromUtf8("^\\p{L}+([ '\\-’]\\p{L}+)*$"));

    if (!reNom.match(c.nom).hasMatch())
        return erreur(QString::fromUtf8("Nom invalide"),
                      QString::fromUtf8("Le nom ne doit contenir que des lettres (pas de chiffres ni de symboles)."),
                      ui->editNom);
    if (c.nom.size() < 2)
        return erreur(QString::fromUtf8("Nom invalide"),
                      QString::fromUtf8("Le nom doit contenir au moins 2 lettres."), ui->editNom);
    if (c.nom.size() > 50)
        return erreur(QString::fromUtf8("Nom invalide"),
                      QString::fromUtf8("Le nom ne doit pas dépasser 50 caractères."), ui->editNom);

    if (!reNom.match(c.prenom).hasMatch())
        return erreur(QString::fromUtf8("Prénom invalide"),
                      QString::fromUtf8("Le prénom ne doit contenir que des lettres (pas de chiffres ni de symboles)."),
                      ui->editPrenom);
    if (c.prenom.size() < 2)
        return erreur(QString::fromUtf8("Prénom invalide"),
                      QString::fromUtf8("Le prénom doit contenir au moins 2 lettres."), ui->editPrenom);
    if (c.prenom.size() > 50)
        return erreur(QString::fromUtf8("Prénom invalide"),
                      QString::fromUtf8("Le prénom ne doit pas dépasser 50 caractères."), ui->editPrenom);

    // --- 4) téléphone tunisien : +216 suivi de 8 chiffres
    //     (on contrôle la saisie brute : formData() ne reformate que les numéros valides)
    const QString eTel = Client::erreurTel(ui->editTel->text());
    if (!eTel.isEmpty())
        return erreur(QString::fromUtf8("Téléphone invalide"), eTel, ui->editTel);

    // --- 5) email (obligatoire : coordonnée du client) : doit être valide
    static const QRegularExpression reMail(
        "^[A-Za-z0-9._%+\\-]+@[A-Za-z0-9.\\-]+\\.[A-Za-z]{2,}$");
    if (!reMail.match(c.email).hasMatch())
        return erreur(QString::fromUtf8("Email invalide"),
                      QString::fromUtf8("L'adresse email n'est pas valide (exemple : nom@domaine.com)."),
                      ui->editEmail);
    if (c.email.size() > 100)
        return erreur(QString::fromUtf8("Email invalide"),
                      QString::fromUtf8("L'adresse email ne doit pas dépasser 100 caractères."), ui->editEmail);

    // --- 6) adresse
    const QString eAdr = Client::erreurAdresse(c.adresse);
    if (!eAdr.isEmpty())
        return erreur(QString::fromUtf8("Adresse invalide"), eAdr, ui->editAdresse);

    // --- 7) unicité de l'identifiant (mémoire + base Oracle)
    //     ancienId vide = ajout ; sinon l'ID d'origine est exclu de la recherche.
    bool sqlOk = true;
    const bool dejaEnMemoire = (indexOfId(c.id) >= 0) && c.id != ancienId;
    const bool dejaEnBase = Client::idExiste(c.id, ancienId, &sqlOk);
    if (!sqlOk) {
        QMessageBox::critical(this, QString::fromUtf8("Base de données"),
            QString::fromUtf8("Impossible de vérifier l'unicité de l'identifiant.\n\nDétail : ")
                + Client::derniereErreur());
        return false;
    }
    if (dejaEnMemoire || dejaEnBase) {
        const QString prochain = nextId();
        return erreur(QString::fromUtf8("Identifiant déjà utilisé"),
            QString::fromUtf8("L'identifiant %1 est déjà attribué à un autre client.").arg(c.id)
            + (prochain.isEmpty() ? QString()
               : QString::fromUtf8("\n\nPremier identifiant disponible : %1.\n"
                                   "Le bouton « Réinitialiser » le propose automatiquement.").arg(prochain)),
            ui->editId);
    }
    return true;
}

// Boîte de dialogue de confirmation : tableau « Ancienne valeur / Nouvelle valeur »
// limité aux champs réellement modifiés. Renvoie true si l'utilisateur confirme.
bool MainWindow::confirmerModification(const Client &ancien, const Client &nouveau)
{
    struct Ligne { QString champ, avant, apres; };
    QVector<Ligne> diff;
    auto cmp = [&diff](const QString &champ, const QString &a, const QString &b) {
        if (a != b) diff.append(Ligne{ champ, a, b });
    };
    cmp(QString::fromUtf8("ID Client"),         ancien.id,        nouveau.id);
    cmp(QString::fromUtf8("Nom"),               ancien.nom,       nouveau.nom);
    cmp(QString::fromUtf8("Prénom"),            ancien.prenom,    nouveau.prenom);
    cmp(QString::fromUtf8("Téléphone"),         ancien.tel,       nouveau.tel);
    cmp(QString::fromUtf8("Email"),             ancien.email,     nouveau.email);
    cmp(QString::fromUtf8("Adresse"),           ancien.adresse,   nouveau.adresse);
    cmp(QString::fromUtf8("Type de client"),    ancien.type,      nouveau.type);
    cmp(QString::fromUtf8("Date d'inscription"), ancien.date,     nouveau.date);
    cmp(QString::fromUtf8("Remarques"),         ancien.remarques, nouveau.remarques);

    auto cellule = [](const QString &v) {
        return v.isEmpty() ? QString::fromUtf8("<i style='color:#888'>(vide)</i>")
                           : v.toHtmlEscaped().replace("\n", "<br>");
    };

    QString html = QString::fromUtf8(
        "<p>Vous êtes sur le point de modifier le client <b>%1 %2</b> (%3).<br>"
        "Voici les modifications qui seront enregistrées :</p>"
        "<table border='1' cellspacing='0' cellpadding='6'>"
        "<tr style='background:#efe3cf'><th align='left'>Champ</th>"
        "<th align='left'>Ancienne valeur</th><th align='left'>Nouvelle valeur</th></tr>")
        .arg(ancien.prenom.toHtmlEscaped(), ancien.nom.toHtmlEscaped(), ancien.id.toHtmlEscaped());
    for (const Ligne &l : diff)
        html += "<tr><td><b>" + l.champ + "</b></td><td>" + cellule(l.avant)
              + "</td><td>" + cellule(l.apres) + "</td></tr>";
    html += "</table>";
    if (ancien.id != nouveau.id)
        html += QString::fromUtf8("<p style='color:#B03A3A'><b>Attention :</b> l'identifiant du client "
                                  "va changer de %1 à %2.</p>")
                    .arg(ancien.id.toHtmlEscaped(), nouveau.id.toHtmlEscaped());
    html += QString::fromUtf8("<p>Confirmer la modification ?</p>");

    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(QString::fromUtf8("Confirmation de la modification"));
    box.setTextFormat(Qt::RichText);
    box.setText(html);
    QPushButton *btnConfirmer = box.addButton(QString::fromUtf8("Confirmer"), QMessageBox::AcceptRole);
    QPushButton *btnAnnuler   = box.addButton(QString::fromUtf8("Annuler"),   QMessageBox::RejectRole);
    box.setDefaultButton(btnAnnuler);
    box.setEscapeButton(btnAnnuler);
    box.exec();
    return box.clickedButton() == btnConfirmer;
}

// ------------------------------------------------------------------ actions

void MainWindow::reinitialiser()
{
    ui->tableClients->clearSelection();
    ui->editId->setText(nextId());
    ui->editNom->clear();
    ui->editPrenom->clear();
    ui->editTel->clear();
    ui->editEmail->clear();
    ui->editAdresse->clear();
    ui->comboType->setCurrentText("Standard");
    ui->dateInscription->setDate(QDate::currentDate());
    ui->editRemarques->clear();
    ui->editNom->setFocus();
}

void MainWindow::ajouter()
{
    Client c = formData();
    // aucune opération si une règle n'est pas respectée (champs, formats, doublon d'ID)
    if (!valider(c)) return;

    if (!c.ajouter()) {
        QMessageBox::critical(this, QString::fromUtf8("Base de données"),
            QString::fromUtf8("L'ajout du client a échoué. Aucune donnée n'a été enregistrée.\n\nDétail : ")
                + Client::derniereErreur());
        return;
    }
    clients = Client::lister();
    refreshTable(c.id);
    status("Client " + c.id + QString::fromUtf8(" ajouté."));
    QMessageBox::information(this, QString::fromUtf8("Ajout réussi"),
        QString::fromUtf8("Le client %1 %2 (%3) a été ajouté avec succès.")
            .arg(c.prenom, c.nom, c.id));
}

void MainWindow::modifier()
{
    const QString oldId = selectedId();
    const int idx = indexOfId(oldId);
    if (oldId.isEmpty() || idx < 0) {
        QMessageBox::warning(this, QString::fromUtf8("Aucune sélection"),
            QString::fromUtf8("Sélectionnez d'abord un client dans la liste, puis modifiez les "
                              "informations souhaitées dans le formulaire."));
        return;
    }
    const Client ancien = clients[idx];   // valeurs actuelles (issues d'Oracle)

    Client c = formData();
    if (!valider(c, oldId)) return;

    // seules les informations réellement changées comptent
    if (c.id == ancien.id && c.nom == ancien.nom && c.prenom == ancien.prenom
        && c.tel == ancien.tel && c.email == ancien.email && c.adresse == ancien.adresse
        && c.type == ancien.type && c.date == ancien.date && c.remarques == ancien.remarques) {
        QMessageBox::information(this, QString::fromUtf8("Aucune modification"),
            QString::fromUtf8("Aucune information n'a été modifiée pour le client %1.").arg(ancien.id));
        return;
    }

    // confirmation : ancienne valeur / nouvelle valeur
    if (!confirmerModification(ancien, c)) {
        remplirFormulaire();              // annulation : on réaffiche les données d'origine
        status(QString::fromUtf8("Modification annulée : aucune donnée n'a été changée."));
        return;
    }

    if (!c.modifier(oldId)) {
        QMessageBox::critical(this, QString::fromUtf8("Base de données"),
            QString::fromUtf8("La modification a échoué. Aucune donnée n'a été changée.\n\nDétail : ")
                + Client::derniereErreur());
        return;
    }
    clients = Client::lister();
    refreshTable(c.id);                   // actualise le tableau et ré-affiche le client modifié
    status("Client " + c.id + QString::fromUtf8(" modifié."));
    QMessageBox::information(this, QString::fromUtf8("Modification réussie"),
        QString::fromUtf8("Les informations du client %1 %2 (%3) ont été mises à jour avec succès.")
            .arg(c.prenom, c.nom, c.id));
}

void MainWindow::supprimer()
{
    const QString id = selectedId();
    const int idx = indexOfId(id);
    if (idx < 0) {
        QMessageBox::warning(this, QString::fromUtf8("Aucune sélection"),
            QString::fromUtf8("Sélectionnez d'abord un client dans la liste."));
        return;
    }
    const Client c = clients[idx];
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(QString::fromUtf8("Confirmation de la suppression"));
    box.setText(QString::fromUtf8("Voulez-vous vraiment supprimer le client %1 %2 (%3) ?")
                    .arg(c.prenom, c.nom, c.id));
    box.setInformativeText(QString::fromUtf8("Cette action est définitive."));
    QPushButton *btnSupprimer = box.addButton(QString::fromUtf8("Supprimer"), QMessageBox::DestructiveRole);
    QPushButton *btnAnnuler   = box.addButton(QString::fromUtf8("Annuler"),   QMessageBox::RejectRole);
    box.setDefaultButton(btnAnnuler);
    box.setEscapeButton(btnAnnuler);
    box.exec();
    if (box.clickedButton() != btnSupprimer) return;

    if (!Client::supprimer(id)) {
        if (Client::derniereErreur().contains(QStringLiteral("ORA-02292"))) {
            QMessageBox::warning(this, QStringLiteral("Client lié à des données"),
                QStringLiteral("Ce client est lié à des enregistrements, par exemple des commandes. "
                               "Sa fiche peut être modifiée."));
            return;
        }
        QMessageBox::critical(this, QString::fromUtf8("Base de données"),
            QString::fromUtf8("La suppression a échoué. Aucune donnée n'a été supprimée.\n\nDétail : ")
                + Client::derniereErreur());
        return;
    }
    clients = Client::lister();
    refreshTable(QString());
    reinitialiser();
    status(QString::fromUtf8("Client %1 supprimé.").arg(id));
    QMessageBox::information(this, QString::fromUtf8("Suppression réussie"),
        QString::fromUtf8("Le client %1 %2 (%3) a été supprimé.").arg(c.prenom, c.nom, c.id));
}

void MainWindow::exporterPdf()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Exporter en PDF", "liste_clients.pdf", "PDF (*.pdf)");
    if (path.isEmpty()) return;

    QString rows;
    for (const Client &c : sortedFiltered())
        rows += "<tr><td>" + c.id.toHtmlEscaped() + "</td><td>" + c.nom.toHtmlEscaped()
              + "</td><td>" + c.prenom.toHtmlEscaped() + "</td><td>" + c.tel.toHtmlEscaped()
              + "</td><td>" + c.date + "</td><td>" + c.type + "</td></tr>";

    const QString html =
        "<h2 style='color:#0b2a4a'>FashioNova - Liste des clients</h2>"
        "<table border='1' cellspacing='0' cellpadding='6' width='100%'>"
        "<tr style='background:#efe3cf'><th>ID</th><th>Nom</th><th>Prénom</th>"
        "<th>Téléphone</th><th>Date d'inscription</th><th>Statut</th></tr>" + rows + "</table>";

    if (!FashionNovaPdf::write(path, QStringLiteral("GESTION DES CLIENTS - Liste des clients"), html, this)) return;
    status("PDF exporté : " + path);
}
