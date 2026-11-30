#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "icones.h"
#include "statwidgets.h"
#include "widgets.h"
#include "modulepage.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QDir>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QRegularExpressionValidator>
#include <QToolTip>
#include <QEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QScrollBar>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QStackedWidget>
#include <QStyle>
#include <QTableWidget>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

// ============================================================================
//  Charte graphique FashioNova
// ============================================================================
static const QColor NAVY("#0B2A45");
static const QColor TEXTE("#1B2333");
static const QColor OR("#C59A62");

// Date "vide" : le champ Date de création affiche un blanc tant que l'utilisateur
// n'a pas choisi de date (QDateEdit ne peut pas être réellement vide).
static const QDate DATE_VIDE(1900, 1, 1);

// Affiche un message d'erreur rouge sous le champ pendant 2 secondes
static void erreurSaisie(QLineEdit *edit, const QString &msg)
{
    QToolTip::showText(edit->mapToGlobal(QPoint(0, edit->height())), msg, edit, {}, 2500);
}

// Cherche images/<nom>_validee.mp4 : à côté de l'exécutable, dans le dossier courant,
// puis dans le dossier du projet (là où se trouve le dossier images). "" si introuvable.
static QString fichierVideoValidee(const QString &nom)
{
    const QString rel = "images/" + nom + "_validee.mp4";
    QStringList dossiers = {QCoreApplication::applicationDirPath(),
                            QCoreApplication::applicationDirPath() + "/..",
                            QCoreApplication::applicationDirPath() + "/../..",
                            QDir::currentPath()};
#ifdef FASHIONOVA_SRC_DIR
    dossiers << QString(FASHIONOVA_SRC_DIR);
#endif
    for (const QString &d : dossiers) {
        const QString f = QDir(d).absoluteFilePath(rel);
        if (QFileInfo::exists(f)) return QDir::cleanPath(f);
    }
    return QString();
}

static QString nomFichierType(const QString &type)
{
    const QString t = type.trimmed().toLower();
    if (t.contains("robe"))     return "robe";
    if (t.contains("veste"))    return "veste";
    if (t.contains("jupe"))     return "jupe";
    if (t.contains("pantalon")) return "pantalon";
    if (t.contains("shirt"))    return "t_shirt";
    if (t.contains("chapeau"))  return "chapeau";
    if (t.contains("chemise"))  return "chemise_homme";
    return "";
}

// Valeur d'une liste déroulante : "" si « Aucun » (1re ligne) est sélectionné
static QString valeurChoisie(const QComboBox *combo)
{
    return combo->currentIndex() > 0 ? combo->currentText() : QString();
}

// ============================================================================
//  Constructeur / destructeur
// ============================================================================
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);          // construit l'interface dessinée dans mainwindow.ui

    // Images PNG chargées une seule fois (un type sans image affiche « Aperçu non disponible »).
    // Pour un nouveau type : images/<nom>_avant.png, <nom>_vignette1.png, <nom>_vignette2.png
    // dans resources.qrc + la vidéo images/<nom>_validee.mp4 (ex : pantalon_avant.png, pantalon_validee.mp4).
    for (const QString &type : Maquette::types()) {
        const QString n = nomFichierType(type);
        if (n.isEmpty() || !QFileInfo::exists(":/images/" + n + "_avant.png")) continue;
        m_imgAvant[n] = QPixmap(":/images/" + n + "_avant.png");

        // Deux vignettes PNG de la vidéo MP4 (début + milieu) pour les miniatures et le tableau
        if (QFileInfo::exists(":/images/" + n + "_vignette1.png")) {
            m_imgValidee[n]  = QPixmap(":/images/" + n + "_vignette1.png");
            m_imgValidee2[n] = QPixmap(":/images/" + n + "_vignette2.png");
        }
    }

    configurerInterface();
    appliquerStyle();

    rafraichirListe();
    // À l'ouverture : formulaire vide (champs texte vides, listes sur « Aucun », ID vide)
    onReinitialiser();
    afficherPage(nbPages());   // tableau sur la dernière page (les dernières maquettes ajoutées)

    // Métier innovant 2 : vérification automatique des retards (toutes les 60 s)
    m_timerRetard = new QTimer(this);
    connect(m_timerRetard, &QTimer::timeout, this, &MainWindow::rafraichirListe);   // relit Oracle + retards
    m_timerRetard->start(60 * 1000);
    QTimer::singleShot(900, this, &MainWindow::verifierRetards);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ============================================================================
//  Réglages de l'interface (ce que Qt Designer ne sait pas faire seul)
// ============================================================================
static void ajouterOmbre(QWidget *w, int flou, int alpha)
{
    auto *ombre = new QGraphicsDropShadowEffect(w);
    ombre->setBlurRadius(flou);
    ombre->setOffset(0, 2);
    ombre->setColor(QColor(120, 90, 50, alpha));
    w->setGraphicsEffect(ombre);
}

static void iconeBouton(QAbstractButton *b, const QString &icone, const QColor &c, int taille)
{
    b->setIcon(Icones::icone(icone, c, taille));
    b->setIconSize(QSize(taille, taille));
}

void MainWindow::configurerInterface()
{
    // ---- Raccourcis vers les widgets du .ui
    m_sidebar          = ui->sidebar;
    m_pages            = ui->stackedWidget;
    m_rechercheGlobale = ui->editRechercheGlobale;
    m_editId           = ui->editId;
    m_editNom          = ui->editNom;
    m_comboType        = ui->comboType;
    m_dateCreation     = ui->dateCreation;
    m_comboStatut      = ui->comboStatut;
    m_pastilleStatut   = ui->pastilleStatut;
    m_fondPastille     = ui->fondPastille;
    m_comboTaille      = ui->comboTaille;
    m_comboEmploye     = ui->comboEmploye;

    // Charger la liste des employés depuis Oracle
    m_comboEmploye->clear();
    m_comboEmploye->addItem("— Employé —", 0);
    for (const auto &emp : Maquette::tousLesEmployes())
        m_comboEmploye->addItem(emp.second, emp.first);
    m_editLargeur      = ui->editLargeur;
    m_editLongueur     = ui->editLongueur;
    m_editDescription  = ui->editDescription;
    m_editVideo        = ui->editVideo;
    m_apercu           = ui->apercu;
    m_mini[0] = ui->mini1;
    m_mini[1] = ui->mini2;
    m_mini[2] = ui->mini3;
    m_boutonPlus       = ui->btnPlus;
    m_rechercheListe   = ui->editRechercheListe;
    m_comboTri         = ui->comboTri;
    m_table            = ui->tableMaquettes;
    m_paginationLayout = ui->layoutPagination;
    m_labelRetard      = ui->labelRetard;
    ui->layoutBasListe->setContentsMargins(0, 4, 0, 4);
    m_donut            = ui->chartType;
    m_courbe           = ui->chartEvolution;
    m_barres           = ui->chartTop;

    // Liste déroulante (flèche) au-dessus du Top 5 : dates de création présentes dans le tableau
    m_comboDateTop = new QComboBox;
    m_comboDateTop->setObjectName("comboDateTop");
    m_comboDateTop->setToolTip("Choisir une date de création : le Top 5 est calculé pour cette date");
    m_comboDateTop->setMinimumHeight(32);
    m_comboDateTop->setStyleSheet(
        "QComboBox { background:#FFFFFF; color:#1B2333; border:1px solid #E3DCD2; border-radius:6px; padding:3px 10px; }"
        "QComboBox QAbstractItemView { background:#FFFFFF; color:#1B2333; selection-background-color:#E8D8C5; selection-color:#0B2D52; }");
    ui->layout_blocTop->insertWidget(1, m_comboDateTop);
    connect(m_comboDateTop, &QComboBox::currentIndexChanged, this, [this]() {
        m_barres->setDonnees(Maquette::top5Frequentes(m_comboDateTop->currentData().toDate()));
    });

    // ---- Menu latéral
    QPixmap logo(":/images/logo.png");
    logo.setDevicePixelRatio(2.0);
    ui->labelLogo->clear();   // le logo est maintenant dessiné dans l'image du menu (sidebar.png)

    // Image du mannequin + slogan "Fashion is a lifestyle" sous les modules
    m_imageSidebar = new QLabel(m_sidebar);
    m_imageSidebar->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_imageSidebar->setStyleSheet("background: transparent;");
    m_imageSidebar->lower();
    m_sidebar->installEventFilter(this);
    ui->layoutSidebar->setSpacing(6);   // espacement régulier entre les boutons

    m_navGroupe = new QButtonGroup(this);
    const QList<QPushButton *> nav = {ui->btnClients, ui->btnEmployes, ui->btnCommandes,
                                      ui->btnMaquettes, ui->btnMachines, ui->btnArticles};
    const QStringList icons = {"users", "employes", "clipboard", "mannequin", "gear", "tag"};
    for (int i = 0; i < nav.size(); ++i) {
        nav[i]->setIcon(Icones::iconeDouble(icons[i], Qt::white, NAVY, 22));
        nav[i]->setIconSize(QSize(22, 22));
        nav[i]->setFixedHeight(40);
        m_navGroupe->addButton(nav[i], i);
    }
    connect(m_navGroupe, &QButtonGroup::idClicked, this, [this](int id) {
        m_pages->setCurrentIndex(id);
        if (id == 3) {                       // on entre dans l'interface Maquettes
            rafraichirListe();
            onReinitialiser();               // formulaire vide (ID vide, listes sur « Aucun »)
            afficherPage(nbPages());         // tableau sur la dernière page
        }
    });
    ui->btnMaquettes->setChecked(true);
    m_pages->setCurrentIndex(3);

    // ---- Pages Commandes et Machines : boutons Ajouter/Modifier/Supprimer/Afficher
    //      NON fonctionnels (ils ouvrent seulement un formulaire d'exemple)
    {
        using T = ChampForm;
        auto remplacer = [this](QWidget *ancien, ModulePage *page) {
            QLayout *lay = ancien->layout();
            while (QLayoutItem *it = lay->takeAt(0)) {   // enlève le texte "géré par un autre membre"
                delete it->widget();
                delete it;
            }
            lay->setContentsMargins(0, 0, 0, 0);
            lay->addWidget(page);
        };

        remplacer(ui->pageCommandes, new ModulePage("Commandes",
            { {"ID", T::Texte, {}}, {"Client", T::Texte, {}}, {"Date", T::Date, {}},
              {"Montant (DT)", T::Nombre, {}},
              {"Statut", T::Choix, {"En cours", "Livrée", "Annulée"}},
              {"Remarques", T::Description, {}} },
            { {"CMD-001", "Sarra Ben Ali",  "02/10/2026", "450", "En cours", "Robe de soirée"},
              {"CMD-002", "Mohamed Trabelsi", "03/10/2026", "280", "Livrée", "Veste en lin"},
              {"CMD-003", "Ines Gharbi",    "05/10/2026", "190", "En cours", "Jupe plissée"},
              {"CMD-004", "Yassine Hamdi",  "06/10/2026", "620", "Annulée",  "Costume sur mesure"} },
            ui->pageCommandes));

        remplacer(ui->pageMachines, new ModulePage("Machines",
            { {"Référence", T::Texte, {}}, {"Nom", T::Texte, {}},
              {"Type", T::Choix, {"Couture", "Coupe", "Broderie", "Repassage"}},
              {"Date d'achat", T::Date, {}},
              {"État", T::Choix, {"Fonctionnelle", "En panne", "En maintenance"}},
              {"Notes", T::Description, {}} },
            { {"MCH-01", "Surjeteuse Juki", "Couture",   "12/01/2024", "Fonctionnelle",  "Atelier 1"},
              {"MCH-02", "Table de coupe",  "Coupe",     "03/03/2023", "Fonctionnelle",  "Atelier 1"},
              {"MCH-03", "Brodeuse Brother", "Broderie", "21/06/2025", "En maintenance", "Atelier 2"},
              {"MCH-04", "Fer industriel",  "Repassage", "15/09/2022", "En panne",       "Atelier 2"} },
            ui->pageMachines));
    }

    // ---- Barre du haut
    iconeBouton(ui->btnMenu, "menu", TEXTE, 26);
    connect(ui->btnMenu, &QToolButton::clicked, this, [this]() { m_sidebar->setVisible(!m_sidebar->isVisible()); });
    m_rechercheGlobale->addAction(Icones::icone("search", QColor("#8A94A3"), 18), QLineEdit::LeadingPosition);

    iconeBouton(ui->btnCloche, "bell", TEXTE, 28);
    connect(ui->btnCloche, &QToolButton::clicked, this, &MainWindow::onCloche);
    m_badgeCloche = new QLabel("0", ui->btnCloche);
    m_badgeCloche->setObjectName("badgeCloche");
    m_badgeCloche->setAlignment(Qt::AlignCenter);
    m_badgeCloche->setFixedSize(17, 17);
    m_badgeCloche->move(22, 2);

    ui->labelAvatar->setPixmap(Icones::pixmap("avatar", NAVY, 40));
    iconeBouton(ui->btnCompte, "chevron", TEXTE, 18);
    ui->btnCompte->setPopupMode(QToolButton::InstantPopup);
    QMenu *menuCompte = new QMenu(ui->btnCompte);
    menuCompte->addAction("Designer / Responsable Création")->setEnabled(false);
    menuCompte->addSeparator();
    menuCompte->addAction("Quitter", qApp, &QApplication::quit);
    ui->btnCompte->setMenu(menuCompte);
    ui->btnCompte->setStyleSheet("QToolButton::menu-indicator { image: none; }");

    // ---- Bannière + en-têtes des cartes
    ui->banniere->setImage(QPixmap(":/images/banniere.png"));
    ui->iconeFormulaire->setPixmap(Icones::pixmap("mannequin", NAVY, 26));
    ui->iconeListe->setPixmap(Icones::pixmap("list", NAVY, 26));
    ui->iconeStats->setPixmap(Icones::pixmap("stats", NAVY, 26));
    for (QWidget *c : {static_cast<QWidget *>(ui->carteFormulaire), static_cast<QWidget *>(ui->carteListe),
                       static_cast<QWidget *>(ui->carteStats)})
        ajouterOmbre(c, 18, 28);
    for (QWidget *b : {static_cast<QWidget *>(ui->blocType), static_cast<QWidget *>(ui->blocEvolution),
                       static_cast<QWidget *>(ui->blocTop)})
        ajouterOmbre(b, 14, 22);

    // ---- Formulaire
    ui->iconeId->setPixmap(Icones::pixmap("idcard", TEXTE, 20));
    ui->iconeNom->setPixmap(Icones::pixmap("namecard", TEXTE, 20));
    ui->iconeType->setPixmap(Icones::pixmap("type", TEXTE, 20));
    ui->iconeTaille->setPixmap(Icones::pixmap("taille", TEXTE, 20));
    ui->iconeLargeur->setPixmap(Icones::pixmap("largeur", TEXTE, 20));
    ui->iconeLongueur->setPixmap(Icones::pixmap("longueur", TEXTE, 20));

    // ID_MAQUETTE : automatique. Le champ n'est pas modifiable au clavier (pas de doublon) ;
    // un clic dessus donne le prochain ID libre (MAX(ID_MAQUETTE) + 1) -> voir eventFilter().
    m_editId->setValidator(new QIntValidator(1, 999999999, m_editId));
    m_editId->setReadOnly(true);
    m_editId->setCursor(Qt::PointingHandCursor);
    m_editId->setPlaceholderText("Cliquez ici : ID automatique");
    m_editId->setToolTip("Cliquez pour obtenir automatiquement le prochain ID (le dernier ID + 1)");
    m_editId->installEventFilter(this);

    // NOM_MAQUETTE : lettres et espaces uniquement (pas de chiffres)
    m_editNom->setValidator(new QRegularExpressionValidator(
        QRegularExpression("^[\\p{L} ]*$"), m_editNom));
    connect(m_editNom, &QLineEdit::inputRejected, this, [this]() {
        erreurSaisie(m_editNom, "⚠ Le nom accepte uniquement des lettres — pas de chiffres !");
    });

    // LARGEUR et LONGUEUR : nombres réels uniquement (float) — accepte "45", "45.5", "45,5"
    QRegularExpression reMesure("^\\d{1,3}([.,]\\d{1,2})?$");
    m_editLargeur->setValidator(new QRegularExpressionValidator(reMesure, m_editLargeur));
    connect(m_editLargeur, &QLineEdit::inputRejected, this, [this]() {
        erreurSaisie(m_editLargeur, "⚠ Largeur : saisissez un nombre réel (ex : 45.5) — pas de texte !");
    });
    m_editLongueur->setValidator(new QRegularExpressionValidator(reMesure, m_editLongueur));
    connect(m_editLongueur, &QLineEdit::inputRejected, this, [this]() {
        erreurSaisie(m_editLongueur, "⚠ Longueur : saisissez un nombre réel (ex : 120.0) — pas de texte !");
    });

    // ---- Attributs qui changent selon le type (mesures en cm, nombre réel)
    // Chaque mesure a sa ligne dans mainwindow.ui : label<Nom>, champ<Nom>, icone<Nom>, edit<Nom>
    // (ex : TOUR_TAILLE -> labelTourTaille, champTourTaille, iconeTourTaille, editTourTaille).
    // Seules les lignes du type choisi sont affichées (voir mettreAJourMesures()).
    for (const MesureType &mesure : Maquette::mesuresPossibles()) {
        QString nom;                                         // TOUR_TAILLE -> TourTaille
        for (const QString &mot : mesure.getColonne().split('_'))
            nom += mot.left(1).toUpper() + mot.mid(1).toLower();

        QLineEdit *edit = findChild<QLineEdit *>("edit" + nom);
        QWidget *label  = findChild<QWidget *>("label" + nom);
        QWidget *champ  = findChild<QWidget *>("champ" + nom);
        if (!edit || !label || !champ) continue;
        if (QLabel *icone = findChild<QLabel *>("icone" + nom))
            icone->setPixmap(Icones::pixmap("mesure", TEXTE, 20));

        edit->setPlaceholderText("en cm, ex : " + mesure.getExemple());
        // Validation float : accepte "45", "45.5", "45,5" — bloque le texte
        edit->setValidator(new QRegularExpressionValidator(
            QRegularExpression("^\\d{1,3}([.,]\\d{1,2})?$"), edit));
        const QString libelle = mesure.getLibelle();
        const QString exemple = mesure.getExemple();
        connect(edit, &QLineEdit::inputRejected, this, [edit, libelle, exemple]() {
            erreurSaisie(edit, "⚠ " + libelle + " : saisissez un nombre réel (ex : " + exemple + ") — pas de texte !");
        });
        if (!Maquette::colonnePresente(mesure.getColonne())) {   // colonne non créée dans Oracle
            edit->setEnabled(false);
            edit->setPlaceholderText("colonne absente (voir maquettes_oracle.sql)");
        }
        m_editMesures[mesure.getColonne()]   = edit;
        m_lignesMesures[mesure.getColonne()] = {label, champ};
    }

    // Date de création : vide au départ ; un clic (ou le bouton calendrier) met la date du jour
    m_dateCreation->setMinimumDate(DATE_VIDE);
    m_dateCreation->setSpecialValueText(" ");
    m_dateCreation->setMaximumDate(QDate::currentDate());
    m_dateCreation->setDate(DATE_VIDE);
    m_dateCreation->installEventFilter(this);
    if (QLineEdit *zoneDate = m_dateCreation->findChild<QLineEdit *>())   // zone de texte interne
        zoneDate->installEventFilter(this);
    iconeBouton(ui->btnCalendrier, "calendar", TEXTE, 20);
    connect(ui->btnCalendrier, &QToolButton::clicked, this, [this]() {
        if (m_dateCreation->date() == DATE_VIDE) m_dateCreation->setDate(QDate::currentDate());
        m_dateCreation->setFocus();
        QKeyEvent ev(QEvent::KeyPress, Qt::Key_F4, Qt::NoModifier);
        QApplication::sendEvent(m_dateCreation, &ev);
    });
    ui->labelDescription->setContentsMargins(0, 14, 0, 0);
    connect(ui->btnParcourirVideo, &QPushButton::clicked, this, [this]() {
        const QString chemin = QFileDialog::getOpenFileName(this, "Choisir une vidéo", "", "Vidéos MP4 (*.mp4)");
        if (!chemin.isEmpty()) m_editVideo->setText(chemin);
    });

    iconeBouton(ui->btnReinitialiser, "reset", TEXTE, 18);
    iconeBouton(ui->btnAjouter, "plus", Qt::white, 20);
    iconeBouton(ui->btnModifier, "pencil", Qt::white, 20);
    iconeBouton(ui->btnSupprimer, "trash", TEXTE, 20);
    m_boutonPlus->setIconSize(QSize(26, 26));

    m_apercu->boutonCrayon()->setToolTip("Modifier la vidéo de présentation");
    connect(m_apercu->boutonCrayon(), &QToolButton::clicked, this, &MainWindow::onChoisirVideo);
    for (int i = 0; i < 3; ++i)
        connect(m_mini[i], &Miniature::clique, this, [this, i]() {
            if (!m_mini[i]->image().isNull()) m_apercu->afficherImage(m_mini[i]->image());
        });

    connect(ui->btnReinitialiser, &QPushButton::clicked, this, &MainWindow::onReinitialiser);
    // Connexion des boutons aux véritables opérations CRUD Oracle.
    connect(ui->btnAjouter, &QPushButton::clicked, this, &MainWindow::onAjouter);
    connect(ui->btnModifier, &QPushButton::clicked, this, &MainWindow::onModifier);
    connect(ui->btnSupprimer, &QPushButton::clicked, this, &MainWindow::onSupprimer);
    connect(m_boutonPlus,     &QToolButton::clicked, this, &MainWindow::onBoutonPlus);

    // L'image change dès que Type ou Statut change
    connect(m_comboType,   &QComboBox::currentTextChanged, this, &MainWindow::mettreAJourImageMaquette);
    // Les attributs (mesures) changent dès que le Type change
    connect(m_comboType,   &QComboBox::currentTextChanged, this, &MainWindow::mettreAJourMesures);
    connect(m_comboStatut, &QComboBox::currentTextChanged, this, &MainWindow::mettreAJourImageMaquette);
    // Bouton Parcourir vidéo : actif seulement si statut = Validée
    connect(m_comboStatut, &QComboBox::currentTextChanged, this, [this](const QString &s) {
        const bool validee = s.startsWith("Valid");
        ui->btnParcourirVideo->setEnabled(validee);
        m_editVideo->setEnabled(validee);
    });

    // ---- Liste
    m_rechercheListe->addAction(Icones::icone("search", TEXTE, 16), QLineEdit::LeadingPosition);
    const QStringList cles = {"", "date", "type", "statut"};
    for (int i = 0; i < cles.size(); ++i) m_comboTri->setItemData(i, cles[i]);
    iconeBouton(ui->btnExporterPdf, "pdf", Qt::white, 20);

    m_table->horizontalHeaderItem(0)->setIcon(Icones::icone("box", QColor("#5B6472"), 18));
    m_table->setIconSize(QSize(14, 14));
    m_table->setTextElideMode(Qt::ElideRight);
    m_table->setWordWrap(true);            // Nom / Type longs : sur 2 lignes au lieu d'être coupés
    QHeaderView *hh = m_table->horizontalHeader();
    hh->setFixedHeight(54);                                   // titres sur 2 lignes
    hh->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    hh->setMinimumSectionSize(30);
    // Titres longs sur deux lignes : tout le texte reste visible
    m_table->horizontalHeaderItem(4)->setText("Date de\ncréation");
    m_table->horizontalHeaderItem(5)->setText("ID\nEmployé");
    // Largeurs : ID, Date, Employé, Statut = largeur de leur contenu (rien n'est coupé),
    // Nom et Type se partagent le reste, case à cocher et aperçu fixes.
    hh->setSectionResizeMode(0, QHeaderView::Fixed);
    hh->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    hh->setSectionResizeMode(2, QHeaderView::Stretch);
    hh->setSectionResizeMode(3, QHeaderView::Stretch);
    hh->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    hh->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    hh->setSectionResizeMode(6, QHeaderView::Fixed);
    hh->setSectionResizeMode(7, QHeaderView::Fixed);
    m_table->setColumnWidth(0, 38);   // checkbox
    m_table->setColumnWidth(6, 96);   // statut (badge)
    m_table->setColumnWidth(7, 80);   // aperçu
    m_table->setFixedHeight(54 + LIGNES_PAR_PAGE * HAUTEUR_LIGNE + 2);

    connect(m_rechercheListe, &QLineEdit::textChanged, this, [this]() { m_pageCourante = 1; rafraichirListe(); });
    connect(m_comboTri, &QComboBox::currentIndexChanged, this, [this]() { m_pageCourante = 1; rafraichirListe(); });

    // DESCRIPTION : bloquer les chiffres en temps réel + message d'erreur
    connect(m_editDescription, &QTextEdit::textChanged, this, [this]() {
        QString texte = m_editDescription->toPlainText();
        QString filtre = texte;
        filtre.remove(QRegularExpression("\\d"));   // supprime tous les chiffres
        if (filtre != texte) {
            int pos = m_editDescription->textCursor().position() - (texte.length() - filtre.length());
            m_editDescription->blockSignals(true);
            m_editDescription->setPlainText(filtre);
            QTextCursor c = m_editDescription->textCursor();
            c.setPosition(qMax(0, pos));
            m_editDescription->setTextCursor(c);
            m_editDescription->blockSignals(false);
            // Message d'erreur sous le champ
            QToolTip::showText(
                m_editDescription->mapToGlobal(QPoint(0, m_editDescription->height())),
                "⚠ La description accepte uniquement des lettres — pas de chiffres !",
                m_editDescription, {}, 2500);
        }
    });
    connect(m_table, &QTableWidget::cellClicked, this, &MainWindow::onLigneCliquee);
    connect(m_rechercheGlobale, &QLineEdit::textChanged, m_rechercheListe, &QLineEdit::setText);
    connect(ui->btnExporterPdf, &QPushButton::clicked, this, &MainWindow::onExporterPdf);

    // Case de l'en-tête : tout cocher / tout décocher (page affichée)
    connect(hh, &QHeaderView::sectionClicked, this, [this](int col) {
        if (col != 0) return;
        m_toutCoche = !m_toutCoche;
        m_table->horizontalHeaderItem(0)->setIcon(
            Icones::icone(m_toutCoche ? "boxcheck" : "box", m_toutCoche ? NAVY : QColor("#5B6472"), 18));
        for (int r = 0; r < m_table->rowCount(); ++r)
            m_table->item(r, 0)->setCheckState(m_toutCoche ? Qt::Checked : Qt::Unchecked);
    });
}

// ============================================================================
//  Feuille de style
// ============================================================================
void MainWindow::appliquerStyle()
{
    qApp->setStyleSheet(QString(R"(
        * { font-family: "Segoe UI", "Arial"; }
        QWidget { font-size: 14px; color: #1B2333; }
        QMainWindow, #zoneDroite, #scrollContents, #scrollMaquettes, QStackedWidget, #pageMaquettes { background: #F7F1EA; }

        /* --- Menu latéral --- */
        #sidebar { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #0A2540, stop:1 #071E35); }
        QPushButton[nav="true"] {
            background: transparent; color: #FFFFFF; border: none; border-radius: 6px;
            text-align: left; padding-left: 20px; font-size: 14px; font-weight: 500;
        }
        QPushButton[nav="true"]:hover   { background: rgba(255,255,255,0.12); }
        QPushButton[nav="true"]:checked {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #E5C378, stop:1 #C89538);
            color: #08213B; font-weight: bold;
        }

        /* --- Barre du haut --- */
        #topbar { background: #FBF8F4; border-bottom: 1px solid #EFE7DC; }
        *[role="iconBtn"] { background: transparent; border: none; }
        #editRechercheGlobale { border: 1px solid #E6DED3; border-radius: 19px; padding: 0 14px 0 6px; background: #FFFFFF; font-size: 14px; }
        #badgeCloche { background: #E8853D; color: white; border-radius: 8px; font-size: 10px; font-weight: 700; }
        #labelUser { font-size: 17px; font-weight: 600; }

        /* --- Cartes --- */
        *[role="carte"] { background: #FFFFFF; border: 1px solid #EFE5D8; border-radius: 10px; }
        *[role="entete"] { background: #F2E7D8; border: none; border-top-left-radius: 10px; border-top-right-radius: 10px; }
        *[role="corps"] { background: transparent; }
        *[role="titreCarte"] { font-size: 18px; font-weight: 700; color: #1B2333; }
        *[role="labelChamp"] { font-size: 15px; font-weight: 700; }
        #labelTri   { font-size: 16px; font-weight: 700; }

        /* --- Champs --- */
        *[role="champ"] { background: #FFFFFF; border: 1px solid #E3DCD2; border-radius: 6px; }
        *[role="interne"], *[role="interneGras"] { border: none; background: transparent; padding: 0; font-size: 15px; }
        *[role="interneGras"] { font-weight: 700; }
        QComboBox[role="interne"]::drop-down, QComboBox[role="interneGras"]::drop-down, #comboTri::drop-down { border: none; width: 26px; }
        QComboBox::down-arrow { image: url(:/images/chevron.png); width: 14px; height: 14px; }
        QDateEdit[role="interne"]::drop-down { width: 0px; border: none; }
        /* Champ vidéo : fond blanc, texte lisible */
        #editVideo { background-color: #FFFFFF; color: #1B2333; border: 1px solid #E3DCD2;
                     border-radius: 6px; padding: 5px 10px; selection-background-color: #DCE8F4;
                     selection-color: #0B2D52; }
        #editVideo:disabled { background-color: #F6F1EB; color: #536173; }
        #btnParcourirVideo { background-color: #F1E8DD; color: #0B2D52;
                            border: 1px solid #E3DCD2; border-radius: 7px;
                            padding: 7px 14px; font-weight: 600; }
        #btnParcourirVideo:hover { background-color: #E8D8C5; }

        /* Dialogues de confirmation, alerte et succès : blanc et lisible */
        QMessageBox { background-color: #FFFFFF; color: #1B2333; }
        QMessageBox QLabel { background: transparent; color: #1B2333; font-size: 14px; }
        QMessageBox QTextEdit, QMessageBox QTextBrowser { background: #FFFFFF; color: #1B2333; }
        QMessageBox QPushButton { background-color: #F1E8DD; color: #102C48;
                                 border: 1px solid #D9C9B5; border-radius: 5px;
                                 min-width: 85px; min-height: 30px; padding: 4px 12px; }
        QMessageBox QPushButton:hover { background-color: #E4D3BF; }

        #editDescription { border: 1px solid #E3DCD2; border-radius: 6px; padding: 6px 8px; font-size: 14px; background: #FFFFFF; }
        #editRechercheListe { border: 1px solid #E3DCD2; border-radius: 6px; padding-left: 4px; font-size: 14px; background: #FFFFFF; }
        #comboTri { border: 1px solid #E3DCD2; border-radius: 6px; padding-left: 12px; font-size: 15px; background: #FFFFFF; }
        QComboBox QAbstractItemView { background: white; border: 1px solid #E3DCD2; selection-background-color: #F2E7D8; selection-color: #1B2333; outline: 0; }

        #btnPlus { background: #EFE3D2; border: none; border-radius: 6px; }
        #btnPlus:hover { background: #E7D6BF; }

        /* --- Boutons --- */
        QPushButton { border-radius: 6px; padding: 0 18px; font-size: 15px; font-weight: 600; }
        *[role="btnPrimaire"] { background: #0B2D52; color: white; border: none; }
        *[role="btnPrimaire"]:hover { background: #163F6E; }
        *[role="btnGris"] { background: #708090; color: white; border: none; }
        *[role="btnGris"]:hover { background: #5F6E7D; }
        *[role="btnBeige"] { background: #EFE3D2; color: #1B2333; border: none; }
        *[role="btnBeige"]:hover { background: #E6D5BE; }
        *[role="btnClair"] { background: #E7E7E7; color: #1B2333; border: none; }
        *[role="btnClair"]:hover { background: #DCDCDC; }
        *[role="btnBlanc"] { background: #FFFFFF; color: #1B2333; border: none; padding: 6px 14px; font-size: 14px; }
        *[role="btnBlanc"]:hover { background: #FAF6F1; }

        /* --- Tableau --- */
        QTableWidget { border: 1px solid #EEE6DB; border-radius: 6px; background: #FFFFFF;
                       selection-background-color: #F6EEE3; selection-color: #1B2333; font-size: 13px; }
        QTableWidget::item { border-bottom: 1px solid #F1EBE3; padding-left: 6px; padding-right: 4px; }
        QTableWidget::item:selected { background: #F6EEE3; color: #1B2333; }
        QHeaderView::section { background: #F8F1E8; border: none; border-bottom: 1px solid #EEE6DB;
                               padding-left: 6px; padding-right: 6px; font-weight: 700; font-size: 14px; color: #1B2333; }
        #pageBtn { background: #FFFFFF; border: 1px solid #E6E0D8; border-radius: 4px; padding: 0; font-size: 14px; font-weight: 500; }
        #pageBtn:hover { background: #F6F0E8; }
        #pageBtnActif { background: #0B2A45; color: white; border: none; border-radius: 4px; padding: 0; font-size: 14px; font-weight: 700; }
        #labelRetard { color: #B42318; font-size: 12px; font-weight: 600; }

        /* --- Statistiques --- */
        *[role="blocStat"] { background: #FFFFFF; border: 1px solid #F1EAE0; border-radius: 8px; }
        *[role="titreStat"] { font-weight: 700; font-size: 15px; }
        *[role="placeholder"] { font-size: 20px; color: #6B7280; }

        QScrollBar:vertical { background: transparent; width: 10px; }
        QScrollBar::handle:vertical { background: #D9CDBE; border-radius: 5px; min-height: 40px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )"));
}

// ============================================================================
//  IMAGE : Type + Statut -> image PNG fixe (En cours) ou vidéo MP4 (Validée)
// ============================================================================
QString MainWindow::nomImage(const QString &type) const
{
    const QString n = nomFichierType(type);
    return m_imgAvant.contains(n) ? n : QString();   // "" si ce type n'a pas d'image
}

void MainWindow::mettreAJourImageMaquette()
{
    const QString type = valeurChoisie(m_comboType);
    const QString statut = valeurChoisie(m_comboStatut);
    const bool estValidee = statut.startsWith("Valid");

    // Pastille du statut
    QString point = "#B0B7C3", fond = "#F1F2F4";                    // Aucun
    if (statut == "En cours") { point = "#10A84E"; fond = "#E6F4EA"; }
    else if (estValidee)      { point = "#2F6FB3"; fond = "#E4EEF8"; }
    m_pastilleStatut->setStyleSheet("background:" + point + "; border-radius:7px;");
    m_fondPastille->setStyleSheet("background:" + fond + "; border-top-left-radius:5px; border-bottom-left-radius:5px;");

    const QString nom = nomImage(type);
    if (nom.isEmpty()) {
        m_apercu->afficherVide(type.isEmpty() ? "Choisissez un type" : "Aperçu non disponible pour ce type");
        for (Miniature *mi : m_mini) mi->setImage(QPixmap());
        return;
    }

    const QString fichierVideo = fichierVideoValidee(nom);
    if (estValidee && !fichierVideo.isEmpty())
        m_apercu->afficherVideo(fichierVideo, nom == "veste" ? 0.4 : 1.0);   // validée : vidéo MP4 en boucle
    else
        m_apercu->afficherImage(m_imgAvant[nom]);       // en cours / aucun : image PNG fixe

    m_mini[0]->setImage(m_imgAvant.value(nom));
    m_mini[1]->setImage(m_imgValidee.value(nom));
    m_mini[2]->setImage(m_imgValidee2.value(nom));
}

QPixmap MainWindow::apercuPour(const Maquette &m) const
{
    const QString n = nomImage(m.getType());
    if (!n.isEmpty()) {
        const QPixmap validee = m_imgValidee.value(n);
        return m.getStatut().startsWith("Valid") && !validee.isNull() ? validee : m_imgAvant.value(n);
    }
    return QPixmap();
}

// ============================================================================
//  CRUD
// ============================================================================
// Sélectionne un texte dans une liste déroulante (sans tenir compte des majuscules).
// Valeur vide -> « Aucun ». Si la valeur venant d'Oracle n'existe pas dans la liste,
// elle est ajoutée pour ne pas modifier la donnée sans le vouloir.
static void choisirTexte(QComboBox *combo, const QString &valeur)
{
    if (valeur.trimmed().isEmpty()) {
        combo->setCurrentIndex(0);
        return;
    }
    int i = combo->findText(valeur.trimmed(), Qt::MatchFixedString);
    if (i < 0) {
        combo->addItem(valeur.trimmed());
        i = combo->count() - 1;
    }
    combo->setCurrentIndex(i);
}

// Statut : la liste ne propose que « En cours » et « Validée ».
// Un ancien statut (ex : « En attente ») reste affiché dans le tableau,
// mais le formulaire montre « Aucun » : il faut choisir En cours ou Validée pour modifier.
static void choisirStatut(QComboBox *combo, const QString &valeur)
{
    const QString v = valeur.trimmed().toLower();
    int i = 0;
    if (v.startsWith("valid"))  i = combo->findText("Validée");
    else if (v == "en cours")   i = combo->findText("En cours");
    combo->setCurrentIndex(qMax(0, i));
}

Maquette MainWindow::lireFormulaire() const
{
    // « Aucun » dans une liste -> valeur vide (refusée par le contrôle de saisie)
    const QDate date = m_dateCreation->date() == DATE_VIDE ? QDate() : m_dateCreation->date();
    // ID_EMPLOYE : lu depuis le combo (0 = aucun -> Maquette::ajouter() prend l'employé par défaut)
    const int idEmp = m_comboEmploye->currentData().toInt();
    return Maquette(m_editId->text(), m_editNom->text(), valeurChoisie(m_comboType), date,
                    valeurChoisie(m_comboStatut), m_editDescription->toPlainText(), m_editVideo->text(), 0,
                    valeurChoisie(m_comboTaille),
                    Maquette::lireMesure(m_editLargeur->text()), Maquette::lireMesure(m_editLongueur->text()),
                    lireMesuresDuType(), idEmp);
}

// Mesures du type choisi (seulement les champs affichés), ex : Jupe -> tour de taille + tour de hanches
QMap<QString, double> MainWindow::lireMesuresDuType() const
{
    QMap<QString, double> mesures;
    for (const QString &colonne : Maquette::mesuresDuType(valeurChoisie(m_comboType)))
        if (QLineEdit *e = m_editMesures.value(colonne))
            mesures[colonne] = Maquette::lireMesure(e->text());
    return mesures;
}

// ============================================================================
//  ATTRIBUTS SELON LE TYPE : n'affiche que les mesures du type choisi
//  (ex : Jupe -> Tour de taille, Tour de hanches ; Chapeau -> Tour de tête)
// ============================================================================
void MainWindow::mettreAJourMesures()
{
    const QStringList duType = Maquette::mesuresDuType(valeurChoisie(m_comboType));
    for (auto it = m_lignesMesures.constBegin(); it != m_lignesMesures.constEnd(); ++it)
        for (QWidget *w : it.value())
            w->setVisible(duType.contains(it.key()));
}

// Prochain ID libre (dernier ID de MAQUETTES + 1) dans le champ ID
void MainWindow::genererId()
{
    m_table->clearSelection();
    m_editId->setText(QString::number(Maquette::prochainId()));
    mettreAJourBoutonVideo("");   // nouvel ID : pas encore de vidéo enregistrée
}

void MainWindow::onAjouter()
{
    // ID vide : il est donné automatiquement (comme un clic sur le champ ID)
    if (m_editId->text().trimmed().isEmpty())
        genererId();

    Maquette m = lireFormulaire();
    QString err;
    if (m.ajouter(err)) {
        QMessageBox::information(this, "Ajout", "Maquette ajoutée avec succès.");
        rafraichirListe();
        const int employeChoisi = m_comboEmploye->currentIndex();
        onReinitialiser();                          // formulaire vide pour la prochaine maquette
        m_comboEmploye->setCurrentIndex(employeChoisi);   // on garde l'employé choisi pour la suite
        afficherMaquetteDansTableau(m.getId());     // on voit la nouvelle ligne dans le tableau
    } else {
        QMessageBox::warning(this, "Ajout", "Impossible d'ajouter la maquette." + (err.isEmpty() ? QString() : "\n" + err));
    }
}

void MainWindow::onModifier()
{
    if (m_editId->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Modification impossible",
                             "Sélectionnez d'abord une maquette dans la liste (clic sur une ligne).");
        return;
    }

    Maquette m = lireFormulaire();
    QString err;
    if (m.modifier(err)) {
        QMessageBox::information(this, "Modification", "Maquette modifiée avec succès.");
        rafraichirListe();
        remplirFormulaire(m.getId());
        afficherMaquetteDansTableau(m.getId());     // on voit la ligne modifiée dans le tableau
    } else {
        QMessageBox::warning(this, "Modification", "Impossible de modifier la maquette." + (err.isEmpty() ? QString() : "\n" + err));
    }
}

void MainWindow::onSupprimer()
{
    // 1) Lignes cochées dans le tableau
    QStringList ids;
    for (int r = 0; r < m_table->rowCount(); ++r)
        if (m_table->item(r, 0)->checkState() == Qt::Checked)
            ids << m_table->item(r, 1)->text();

    // 2) Sinon : l'ID du formulaire
    if (ids.isEmpty()) {
        const QString id = m_editId->text().trimmed();
        if (id.isEmpty() || !Maquette::existe(id)) {
            QMessageBox::warning(this, "Suppression", "Cochez des maquettes dans la liste ou sélectionnez une maquette (clic sur une ligne).");
            return;
        }
        ids << id;
    }

    if (QMessageBox::question(this, "Suppression",
                              "Voulez-vous vraiment supprimer : " + ids.join(", ") + " ?") != QMessageBox::Yes)
        return;

    int n = 0;
    QStringList erreurs;
    for (const QString &id : ids) {
        QString err;
        if (Maquette::supprimer(id, &err)) ++n;
        else erreurs << id + (err.isEmpty() ? QString() : " (" + err + ")");
    }

    if (erreurs.isEmpty())
        QMessageBox::information(this, "Suppression",
                                 n > 1 ? QString("%1 maquettes supprimées avec succès.").arg(n)
                                       : QString("Maquette supprimée avec succès."));
    else
        QMessageBox::warning(this, "Suppression",
                             "Impossible de supprimer : " + erreurs.join(", ")
                             + (n > 0 ? QString("\n(%1 maquette(s) supprimée(s) avec succès.)").arg(n) : QString()));

    m_toutCoche = false;
    m_table->horizontalHeaderItem(0)->setIcon(Icones::icone("box", QColor("#5B6472"), 18));
    rafraichirListe();
    onReinitialiser();
    afficherPage(nbPages());                        // dernière page du tableau
}

void MainWindow::onReinitialiser()
{
    // Formulaire vide : champs texte vides, listes déroulantes sur « Aucun »,
    // ID vide (un clic sur le champ ID donne le prochain ID automatiquement)
    m_table->clearSelection();
    m_editId->clear();
    m_editNom->clear();
    m_editNom->setPlaceholderText("Nom de la maquette");
    m_comboType->setCurrentIndex(0);
    m_dateCreation->setMaximumDate(QDate::currentDate());
    m_dateCreation->setDate(DATE_VIDE);
    m_comboStatut->setCurrentIndex(0);
    m_comboTaille->setCurrentIndex(0);
    m_comboEmploye->setCurrentIndex(0);
    m_editLargeur->clear();
    m_editLongueur->clear();
    for (QLineEdit *e : m_editMesures)
        e->clear();
    m_editDescription->clear();
    m_editVideo->clear();
    m_editDescription->setPlaceholderText("Description de la maquette ...");
    // Nouveau formulaire : statut = "En cours" → vidéo désactivée
    ui->btnParcourirVideo->setEnabled(false);
    m_editVideo->setEnabled(false);
    mettreAJourBoutonVideo("");
    mettreAJourImageMaquette();
    mettreAJourMesures();          // Type « Aucun » : seulement Largeur et Longueur
}

void MainWindow::remplirFormulaire(const QString &id)
{
    Maquette m;
    if (!Maquette::charger(id, m)) return;

    m_comboType->blockSignals(true);
    m_comboStatut->blockSignals(true);
    m_editId->setText(m.getId());
    m_editNom->setText(m.getNom());
    choisirTexte(m_comboType, m.getType());
    m_dateCreation->setMaximumDate(QDate::currentDate());
    m_dateCreation->setDate(m.getDateCreation().isValid() ? m.getDateCreation() : DATE_VIDE);
    choisirStatut(m_comboStatut, m.getStatut());
    choisirTexte(m_comboTaille, m.getTaille());
    // Sélectionner l'employé lié à cette maquette
    {
        int idx = m_comboEmploye->findData(m.getIdEmploye());
        m_comboEmploye->setCurrentIndex(idx >= 0 ? idx : 0);
    }
    m_editLargeur->setText(Maquette::texteMesure(m.getLargeur()));
    m_editLongueur->setText(Maquette::texteMesure(m.getLongueur()));
    for (auto it = m_editMesures.constBegin(); it != m_editMesures.constEnd(); ++it)
        it.value()->setText(Maquette::texteMesure(m.getMesure(it.key())));
    m_editDescription->setPlainText(m.getDescription());
    m_editVideo->setText(m.getVideo());

    // Activer/désactiver Parcourir vidéo selon le statut chargé
    {
        const bool validee = m.getStatut().startsWith("Valid");
        ui->btnParcourirVideo->setEnabled(validee);
        m_editVideo->setEnabled(validee);
    }

    m_comboType->blockSignals(false);
    m_comboStatut->blockSignals(false);

    mettreAJourBoutonVideo(m.getVideo());
    mettreAJourImageMaquette();
    mettreAJourMesures();          // attributs du type de cette maquette
}

// ============================================================================
//  LISTE : afficher + rechercher + trier + pagination
// ============================================================================
void MainWindow::rafraichirListe()
{
    // Alerte 7 jours : une maquette non validée depuis plus de 7 jours passe à « En attente » dans Oracle
    Maquette::marquerEnAttente(JOURS_MAX_VALIDATION);
    m_liste = Maquette::afficher(m_rechercheListe->text(), m_comboTri->currentData().toString());
    m_pageCourante = qBound(1, m_pageCourante, nbPages());
    afficherPage(m_pageCourante);
    rafraichirStatistiques();
    verifierRetards();
}

int MainWindow::nbPages() const
{
    return qMax(1, int((m_liste.size() + LIGNES_PAR_PAGE - 1) / LIGNES_PAR_PAGE));
}

// Affiche la page qui contient la maquette "id" et surligne sa ligne
// (sinon : dernière page, là où arrivent les nouvelles maquettes)
void MainWindow::afficherMaquetteDansTableau(const QString &id)
{
    for (int i = 0; i < m_liste.size(); ++i) {
        if (m_liste[i].getId() == id) {
            afficherPage(i / LIGNES_PAR_PAGE + 1);
            m_table->selectRow(i % LIGNES_PAR_PAGE);
            return;
        }
    }
    afficherPage(nbPages());
}

// Colonne « ID Employé » du tableau : la même valeur que ID_EMPLOYE dans Oracle (ex : 21)
QString MainWindow::texteEmploye(int idEmploye) const
{
    return idEmploye > 0 ? QString::number(idEmploye) : "—";
}

void MainWindow::afficherPage(int page)
{
    m_pageCourante = page;
    const int debut = (page - 1) * LIGNES_PAR_PAGE;
    const int fin = qMin(int(m_liste.size()), debut + LIGNES_PAR_PAGE);

    // Mémoriser les cases cochées (la liste peut être rechargée depuis Oracle)
    QSet<QString> coches;
    for (int r = 0; r < m_table->rowCount(); ++r)
        if (m_table->item(r, 0) && m_table->item(r, 1) && m_table->item(r, 0)->checkState() == Qt::Checked)
            coches.insert(m_table->item(r, 1)->text());

    // Mémoriser la ligne surlignée (ex : maquette qu'on vient d'ajouter)
    QString idSurligne;
    const QModelIndexList lignesChoisies = m_table->selectionModel()->selectedRows(1);
    if (!lignesChoisies.isEmpty()) idSurligne = lignesChoisies.first().data().toString();

    m_table->setRowCount(0);
    for (int i = debut; i < fin; ++i) {
        const Maquette &m = m_liste[i];
        const int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setRowHeight(r, HAUTEUR_LIGNE);
        const bool retard = m.estEnRetard(JOURS_MAX_VALIDATION);

        QTableWidgetItem *coche = new QTableWidgetItem;
        coche->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable);
        coche->setCheckState(m_toutCoche || coches.contains(m.getId()) ? Qt::Checked : Qt::Unchecked);
        m_table->setItem(r, 0, coche);
        m_table->setItem(r, 1, new QTableWidgetItem(m.getId()));
        QTableWidgetItem *nom = new QTableWidgetItem(m.getNom());
        nom->setToolTip(m.getNom());                              // texte complet au survol
        m_table->setItem(r, 2, nom);
        QTableWidgetItem *typ = new QTableWidgetItem(m.getType());
        typ->setToolTip(m.getType());
        m_table->setItem(r, 3, typ);
        QTableWidgetItem *date = new QTableWidgetItem(m.getDateCreation().toString("dd/MM/yy"));   // ex : 28/11/26
        date->setToolTip(m.getDateCreation().toString("dd/MM/yyyy"));
        m_table->setItem(r, 4, date);
        // ID_EMPLOYE (lu dans Oracle) + nom de l'employé
        QTableWidgetItem *emp = new QTableWidgetItem(texteEmploye(m.getIdEmploye()));
        const int iEmp = m_comboEmploye->findData(m.getIdEmploye());
        emp->setToolTip("Employé : " + texteEmploye(m.getIdEmploye())
                        + (iEmp > 0 ? "\n" + m_comboEmploye->itemText(iEmp) : QString()));
        m_table->setItem(r, 5, emp);
        m_table->setItem(r, 6, new QTableWidgetItem);
        m_table->setItem(r, 7, new QTableWidgetItem);

        // Badge du statut
        QString fond = "#E3EDF7", texte = "#2C4A6B";                       // En cours
        if (m.getStatut().startsWith("Valid"))  { fond = "#E2F1E3"; texte = "#2E7D32"; }
        else if (m.getStatut() == "En attente") { fond = "#FAE6CF"; texte = "#A0622A"; }
        QWidget *cBadge = new QWidget;
        QHBoxLayout *hb = new QHBoxLayout(cBadge);
        hb->setContentsMargins(0, 0, 10, 0);
        QLabel *badge = new QLabel(m.getStatut());
        badge->setAlignment(Qt::AlignCenter);
        badge->setFixedSize(84, 24);
        badge->setStyleSheet(QString("background:%1; color:%2; border-radius:4px; font-size:13px; font-weight:500;").arg(fond, texte));
        hb->addWidget(badge);
        cBadge->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_table->setCellWidget(r, 6, cBadge);

        // Aperçu
        QWidget *cAp = new QWidget;
        QHBoxLayout *ha = new QHBoxLayout(cAp);
        ha->setContentsMargins(4, 1, 6, 1);
        Miniature *mini = new Miniature;
        mini->setFixedSize(52, 30);
        mini->setImage(apercuPour(m));
        ha->addWidget(mini);
        cAp->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_table->setCellWidget(r, 7, cAp);

        // Métier 2 : ligne en retard -> rouge pâle (tout statut non-validé)
        // Alerte spéciale : "En attente" dont la date dépasse JOURS_MAX_VALIDATION -> orange
        const bool enAttenteRetard = (m.getStatut() == "En attente")
                                      && m.getDateCreation().isValid()
                                      && m.getDateCreation().daysTo(QDate::currentDate()) > JOURS_MAX_VALIDATION;
        if (retard) {
            const int jours = m.getDateCreation().daysTo(QDate::currentDate());
            const QString tip = QString("⚠ En retard de validation : %1 jours").arg(jours);
            for (int c = 0; c < 8; ++c) {
                if (m_table->item(r, c))
                    m_table->item(r, c)->setForeground(QColor("#B42318"));
                if (m_table->item(r, c))
                    m_table->item(r, c)->setToolTip(tip);
            }
        } else if (enAttenteRetard) {
            // "En attente" depuis trop longtemps : fond orange doux + tooltip d'alerte
            const int jours = m.getDateCreation().daysTo(QDate::currentDate());
            const QString tip = QString("⏳ En attente depuis %1 jours — validation requise").arg(jours);
            for (int c = 0; c < 8; ++c) {
                if (m_table->item(r, c)) {
                    m_table->item(r, c)->setBackground(QColor("#FFF3E0"));
                    m_table->item(r, c)->setForeground(QColor("#A0622A"));
                    m_table->item(r, c)->setToolTip(tip);
                }
            }
        }
    }
    for (int r = 0; r < m_table->rowCount(); ++r)
        if (!idSurligne.isEmpty() && m_table->item(r, 1)->text() == idSurligne)
            m_table->selectRow(r);

    // Hauteur dynamique : s'adapte au nombre réel de lignes (évite l'espace vide en bas)
    const int lignesReelles = m_table->rowCount();
    m_table->setFixedHeight(54 + lignesReelles * HAUTEUR_LIGNE + 2);

    construirePagination(nbPages());
}

void MainWindow::construirePagination(int nbPages)
{
    while (QLayoutItem *it = m_paginationLayout->takeAt(0)) {
        delete it->widget();
        delete it;
    }

    auto ajouterBouton = [this](const QString &texte, const QString &icone, int page, bool actif, bool enabled) {
        QPushButton *b = new QPushButton(texte);
        b->setObjectName(actif ? "pageBtnActif" : "pageBtn");
        b->setFixedSize(34, 34);
        b->setEnabled(enabled);
        b->setCursor(Qt::PointingHandCursor);
        if (!icone.isEmpty()) {
            b->setIcon(Icones::icone(icone, enabled ? QColor("#1B2333") : QColor("#C0C6CE"), 16));
            b->setIconSize(QSize(16, 16));
        }
        if (page > 0) connect(b, &QPushButton::clicked, this, [this, page]() { afficherPage(page); });
        m_paginationLayout->addWidget(b);
    };

    ajouterBouton("", "left", m_pageCourante - 1, false, m_pageCourante > 1);

    const QSet<int> visibles = {1, 2, 3, nbPages, m_pageCourante - 1, m_pageCourante, m_pageCourante + 1};
    QList<int> pages;
    for (int p : visibles) if (p >= 1 && p <= nbPages) pages << p;
    std::sort(pages.begin(), pages.end());
    int precedente = 0;
    for (int p : pages) {
        if (p - precedente > 1) {
            QLabel *l = new QLabel("...");
            l->setFixedWidth(28);
            l->setAlignment(Qt::AlignCenter);
            m_paginationLayout->addWidget(l);
        }
        ajouterBouton(QString::number(p), "", p, p == m_pageCourante, true);
        precedente = p;
    }

    ajouterBouton("", "right", m_pageCourante + 1, false, m_pageCourante < nbPages);
}

void MainWindow::onLigneCliquee(int ligne, int colonne)
{
    if (colonne == 0) return;  // clic sur la case à cocher
    if (QTableWidgetItem *it = m_table->item(ligne, 1)) {
        remplirFormulaire(it->text());
        // Statistiques : chaque consultation d'une maquette (clic dans la liste)
        // compte pour le « Top 5 des maquettes les plus consultées »
        Maquette::incrementerVues(it->text());
        rafraichirStatistiques();
    }
}

// ============================================================================
//  EXPORT PDF
// ============================================================================
void MainWindow::onExporterPdf()
{
    QString chemin = QFileDialog::getSaveFileName(this, "Exporter la liste en PDF",
                                                  "Liste_Maquettes.pdf", "PDF (*.pdf)");
    if (chemin.isEmpty()) return;
    if (!chemin.endsWith(".pdf", Qt::CaseInsensitive)) chemin += ".pdf";

    QString html =
        "<html><body style='font-family:Arial'>"
        "<h1 style='color:#0B2A45; text-align:center'>FASHIONOVA</h1>"
        "<h2 style='text-align:center; color:#A07A3F'>Liste des maquettes</h2>"
        "<p style='text-align:center'>Exporté le " + QDate::currentDate().toString("dd/MM/yyyy") + "</p>"
        "<table width='100%' border='1' cellspacing='0' cellpadding='6' style='border-collapse:collapse'>"
        "<tr style='background:#0B2A45; color:white'>"
        "<th>ID</th><th>Nom</th><th>Type</th><th>Taille</th><th>Largeur (cm)</th><th>Longueur (cm)</th>"
        "<th>Mesures selon le type (cm)</th>"
        "<th>Date de création</th><th>ID Employé</th><th>Statut</th><th>Description</th></tr>";
    for (const Maquette &m : m_liste) {
        const bool retard = m.estEnRetard(JOURS_MAX_VALIDATION);
        html += QString("<tr%1><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td>")
                    .arg(retard ? " style='background:#FDEDEC'" : "",
                         m.getId(), m.getNom().toHtmlEscaped(), m.getType(), m.getTaille(),
                         Maquette::texteMesure(m.getLargeur()), Maquette::texteMesure(m.getLongueur()));
        QStringList mesures;
        for (const QString &colonne : Maquette::mesuresDuType(m.getType()))
            if (m.getMesure(colonne) >= 0)
                mesures << Maquette::mesure(colonne).getLibelle() + " : " + Maquette::texteMesure(m.getMesure(colonne));
        html += "<td>" + mesures.join("<br>").toHtmlEscaped().replace("&lt;br&gt;", "<br>") + "</td>";
        html += QString("<td>%1</td><td>%2</td><td>%3</td><td>%4</td></tr>")
                    .arg(m.getDateCreation().toString("dd/MM/yyyy"),
                         texteEmploye(m.getIdEmploye()).toHtmlEscaped(),
                         m.getStatut() + (retard ? " (en retard)" : ""),
                         m.getDescription().toHtmlEscaped());
    }
    html += "</table><p>Total : " + QString::number(m_liste.size()) + " maquette(s)</p></body></html>";

    QPdfWriter writer(chemin);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setResolution(96);
    writer.setPageMargins(QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter);

    QTextDocument doc;
    doc.setHtml(html);
    doc.setPageSize(writer.pageLayout().paintRectPixels(writer.resolution()).size());
    doc.print(&writer);

    QMessageBox::information(this, "Export PDF", "PDF créé avec succès :\n" + chemin);
    QDesktopServices::openUrl(QUrl::fromLocalFile(chemin));
}

// ============================================================================
//  STATISTIQUES
// ============================================================================
void MainWindow::rafraichirStatistiques()
{
    // Répartition par type : seulement les types qui ont au moins une maquette
    static const QMap<QString, QString> pluriel = {
        {"Robe", "Robes"}, {"Veste", "Vestes"}, {"Jupe", "Jupes"}, {"Pantalon", "Pantalons"},
        {"T-shirt", "T-shirts"}, {"Chapeau", "Chapeaux"}, {"Chemise homme", "Chemises homme"}};
    QList<QPair<QString, int>> parType;
    const QMap<QString, int> t = Maquette::statsParType();
    for (const QString &nom : Maquette::types())
        if (t.value(nom) > 0) parType.append({pluriel.value(nom, nom), t.value(nom)});
    for (auto it = t.constBegin(); it != t.constEnd(); ++it)        // autre type venant d'Oracle
        if (!it.key().trimmed().isEmpty() && !Maquette::types().contains(it.key()) && it.value() > 0)
            parType.append({it.key(), it.value()});
    m_donut->setDonnees(parType);
    m_courbe->setDonnees(Maquette::statsParMois(6));

    // Dates de création présentes dans la table (liste reconstruite seulement si elle a changé)
    const QList<QDate> dates = Maquette::datesCreation();
    QList<QDate> actuelles;
    for (int i = 1; i < m_comboDateTop->count(); ++i)
        actuelles.append(m_comboDateTop->itemData(i).toDate());
    if (m_comboDateTop->count() == 0 || actuelles != dates) {
        const QDate choisie = m_comboDateTop->currentData().toDate();
        m_comboDateTop->blockSignals(true);
        m_comboDateTop->clear();
        m_comboDateTop->addItem("Toutes les dates", QDate());
        for (const QDate &d : dates)
            m_comboDateTop->addItem(d.toString("dd/MM/yyyy"), d);
        const int i = choisie.isValid() ? m_comboDateTop->findData(choisie) : 0;
        m_comboDateTop->setCurrentIndex(i >= 0 ? i : 0);
        m_comboDateTop->blockSignals(false);
    }
    m_barres->setDonnees(Maquette::top5Frequentes(m_comboDateTop->currentData().toDate()));   // sans flèche, sans 0
}

// ============================================================================
//  MÉTIER INNOVANT 1 : vidéo de présentation
// ============================================================================
void MainWindow::mettreAJourBoutonVideo(const QString &video)
{
    const bool aVideo = !video.isEmpty();
    m_boutonPlus->setIcon(Icones::icone(aVideo ? "play" : "plus", OR, 26));
    m_boutonPlus->setToolTip(aVideo ? "Lire la vidéo de présentation : " + QFileInfo(video).fileName()
                                    : "Ajouter une vidéo de présentation");
}

void MainWindow::onChoisirVideo()
{
    const QString id = m_editId->text().trimmed();
    if (!Maquette::existe(id)) {
        QMessageBox::warning(this, "Vidéo", "Enregistrez d'abord la maquette (bouton Ajouter), puis associez une vidéo.");
        return;
    }
    const QString f = QFileDialog::getOpenFileName(this, "Choisir la vidéo de présentation", "",
                                                   "Vidéos MP4 (*.mp4)");
    if (f.isEmpty()) return;
    if (Maquette::enregistrerVideo(id, f)) {
        m_editVideo->setText(f);
        mettreAJourBoutonVideo(f);
        QMessageBox::information(this, "Vidéo", "Vidéo associée à la maquette " + id + " avec succès.");
    } else {
        QMessageBox::warning(this, "Vidéo", "Impossible d'enregistrer la vidéo "
                                            "(chemin de plus de 255 caractères ?).");
    }
}

void MainWindow::onBoutonPlus()
{
    Maquette m;
    if (!Maquette::charger(m_editId->text().trimmed(), m) || m.getVideo().isEmpty()) {
        onChoisirVideo();
        return;
    }
    if (!QFileInfo::exists(m.getVideo())) {
        QMessageBox::warning(this, "Vidéo", "Le fichier vidéo est introuvable :\n" + m.getVideo());
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(m.getVideo()));
}

// ============================================================================
//  MÉTIER INNOVANT 2 : alerte automatique des maquettes en retard
// ============================================================================
void MainWindow::verifierRetards()
{
    if (!m_badgeCloche || !m_labelRetard) return;
    const QList<Maquette> retards = Maquette::enRetard(JOURS_MAX_VALIDATION);
    m_badgeCloche->setText(QString::number(retards.size()));
    m_labelRetard->setText(retards.isEmpty() ? ""
                           : QString("⚠ %1 maquette(s) en retard").arg(retards.size()));

    if (!retards.isEmpty() && !m_alerteDejaAffichee && isVisible()) {
        m_alerteDejaAffichee = true;
        onCloche();
    }
}

void MainWindow::onCloche()
{
    const QList<Maquette> retards = Maquette::enRetard(JOURS_MAX_VALIDATION);
    if (retards.isEmpty()) {
        QMessageBox::information(this, "Alertes", "Aucune maquette en retard de validation.");
        return;
    }
    QString txt = QString("<b>%1 maquette(s) non validée(s) depuis plus de %2 jours :</b><ul>")
                      .arg(retards.size()).arg(JOURS_MAX_VALIDATION);
    for (const Maquette &m : retards)
        txt += QString("<li><b>%1</b> – %2 (%3) : <span style='color:#B42318'>%4 jours</span></li>")
                   .arg(m.getId(), m.getNom().toHtmlEscaped(), m.getStatut())
                   .arg(m.getDateCreation().daysTo(QDate::currentDate()));
    txt += "</ul>";

    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle("Maquettes en retard de validation");
    box.setTextFormat(Qt::RichText);
    box.setText(txt);
    box.exec();
}


// ============================================================================
//  Image du bas du menu latéral (mannequin) : s'adapte à l'espace libre
//  sous le dernier bouton, centrée, jamais au-dessus des modules.
// ============================================================================
void MainWindow::placerImageSidebar()
{
    if (!m_imageSidebar || !m_sidebar) return;
    static const QPixmap full(":/images/sidebar.png");        // 350 x 1600 : logo + fond + mannequin
    static const QPixmap bas(":/images/sidebar_bas.png");     // mannequin seul (haut et bords fondus)
    if (full.isNull() || bas.isNull()) return;

    const int W = m_sidebar->width();
    const int H = m_sidebar->height();
    if (W < 10 || H < 10) return;
    const qreal dpr = m_sidebar->devicePixelRatioF();
    const double k  = double(W) / full.width();

    // Découpage vertical de sidebar.png (3 zones) :
    //  - haute   : médaillon + logo FASHIONOVA
    //  - centrale: fond bleu nuit (étiré) sur lequel se posent les boutons
    //  - basse   : portrait du mannequin + « Fashion is a lifestyle » (collé en bas)
    const int hautSrc  = 262;
    const int basSrc   = 1100;
    const int hautDest = int(hautSrc * k);

    // Le portrait occupe tout l'espace libre sous le dernier bouton (largeur max = menu)
    const int limite   = ui->btnArticles->geometry().bottom() + 8;
    const double ratio = double(bas.height()) / bas.width();
    int gh = int(W * ratio);
    int gw = W;
    if (gh > H - limite) { gh = qMax(0, H - limite); gw = int(gh / ratio); }

    QPixmap img(QSize(W, H) * dpr);
    img.setDevicePixelRatio(dpr);
    img.fill(QColor("#071E35"));
    QPainter p(&img);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.drawPixmap(QRect(0, hautDest - 1, W, H - hautDest + 1), full, QRect(0, hautSrc, full.width(), basSrc - hautSrc));
    p.drawPixmap(QRect(0, 0, W, hautDest), full, QRect(0, 0, full.width(), hautSrc));
    if (gh > 40) p.drawPixmap(QRect((W - gw) / 2, H - gh, gw, gh), bas);   // portrait collé en bas
    p.end();

    m_imageSidebar->setPixmap(img);
    m_imageSidebar->setGeometry(0, 0, W, H);
    m_imageSidebar->lower();
    m_imageSidebar->show();
}

// ============================================================================
//  Rechargement automatique depuis Oracle : chaque fois que l'on revient sur la
//  fenêtre Qt (ex : après un INSERT + COMMIT dans SQL Developer), la liste,
//  les statistiques et les alertes sont relues dans la table MAQUETTES.
// ============================================================================
void MainWindow::changeEvent(QEvent *ev)
{
    QMainWindow::changeEvent(ev);
    if (ev->type() == QEvent::ActivationChange && isActiveWindow() && m_table)
        rafraichirListe();
}

bool MainWindow::eventFilter(QObject *obj, QEvent *ev)
{
    // Clic sur le champ ID -> prochain ID automatique (jamais deux fois le même ID)
    if (obj == m_editId && ev->type() == QEvent::MouseButtonPress)
        genererId();

    // Clic / Tab dans la date encore vide -> date du jour (point de départ pour la modifier)
    if (m_dateCreation && m_dateCreation->date() == DATE_VIDE) {
        const bool clicDate = ev->type() == QEvent::MouseButtonPress
                              && obj->parent() == m_dateCreation && qobject_cast<QLineEdit *>(obj);
        bool tabDate = false;
        if (obj == m_dateCreation && ev->type() == QEvent::FocusIn) {
            const Qt::FocusReason r = static_cast<QFocusEvent *>(ev)->reason();
            tabDate = r == Qt::MouseFocusReason || r == Qt::TabFocusReason || r == Qt::BacktabFocusReason;
        }
        if (clicDate || tabDate)
            m_dateCreation->setDate(QDate::currentDate());
    }

    if (obj == m_sidebar && (ev->type() == QEvent::Resize || ev->type() == QEvent::Show
                             || ev->type() == QEvent::LayoutRequest))
        placerImageSidebar();
    return QMainWindow::eventFilter(obj, ev);
}
