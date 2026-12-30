#include "alertearduino.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

static QString idTexte(int id) { return id >= 0 ? QStringLiteral("%1").arg(id, 2, 10, QLatin1Char('0')) : QStringLiteral("—"); }

AlerteArduino::AlerteArduino(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("FashionNova — Alerte convoyeur"));
    setModal(false);
    setWindowFlag(Qt::WindowStaysOnTopHint, true);
    setMinimumWidth(520);
    setStyleSheet(QStringLiteral(
        "QDialog{background:#F4EBDF;}"
        "QLabel{color:#082849;}"
        "QPushButton{background:#19283f;color:white;border:0;border-radius:6px;padding:9px 18px;font-weight:600;}"
        "QPushButton:hover{background:#2f4564;}"
        "QTableWidget{background:white;border:1px solid #d8c9b4;gridline-color:#eadfce;color:#082849;}"
        "QHeaderView::section{background:#e8d9c3;color:#082849;border:0;padding:5px;font-weight:700;}"));

    auto *racine = new QVBoxLayout(this);
    racine->setContentsMargins(0, 0, 0, 14);
    racine->setSpacing(10);

    // --- bandeau rouge clignotant
    entete = new QFrame(this);
    auto *e = new QHBoxLayout(entete);
    e->setContentsMargins(20, 16, 20, 16);
    icone = new QLabel(QStringLiteral("⚠"), entete);
    icone->setStyleSheet(QStringLiteral("color:white;font-size:44px;background:transparent;"));
    auto *textes = new QVBoxLayout;
    titre = new QLabel(tr("ALERTE CONVOYEUR"), entete);
    titre->setStyleSheet(QStringLiteral("color:white;font-size:22px;font-weight:800;letter-spacing:1px;background:transparent;"));
    sousTitre = new QLabel(entete);
    sousTitre->setWordWrap(true);
    sousTitre->setStyleSheet(QStringLiteral("color:#ffe3e3;font-size:14px;background:transparent;"));
    textes->addWidget(titre);
    textes->addWidget(sousTitre);
    e->addWidget(icone);
    e->addSpacing(10);
    e->addLayout(textes, 1);
    racine->addWidget(entete);

    // --- détails
    auto *corps = new QVBoxLayout;
    corps->setContentsMargins(20, 0, 20, 0);
    corps->setSpacing(6);
    auto ligne = [&](const QString &nom, QLabel *&valeur) {
        auto *l = new QHBoxLayout;
        auto *k = new QLabel(nom, this);
        k->setFixedWidth(130);
        k->setStyleSheet(QStringLiteral("font-weight:700;color:#5b6675;"));
        valeur = new QLabel(this);
        valeur->setStyleSheet(QStringLiteral("font-size:15px;font-weight:600;"));
        l->addWidget(k);
        l->addWidget(valeur, 1);
        corps->addLayout(l);
    };
    ligne(tr("Article (ID)"), lblArticle);
    ligne(tr("Nom"), lblNom);
    ligne(tr("Heure de l'alerte"), lblHeure);
    ligne(tr("Durée de l'alarme"), lblDuree);
    ligne(tr("État"), lblEtat);
    consigne = new QLabel(this);
    consigne->setWordWrap(true);
    consigne->setStyleSheet(QStringLiteral("background:#fff1d6;border:1px solid #c9821a;border-radius:6px;padding:9px;color:#5a3500;"));
    corps->addSpacing(4);
    corps->addWidget(consigne);
    racine->addLayout(corps);

    // --- historique de la session
    auto *hl = new QVBoxLayout;
    hl->setContentsMargins(20, 4, 20, 0);
    auto *th = new QLabel(tr("Historique des alertes (session)"), this);
    th->setStyleSheet(QStringLiteral("font-weight:700;"));
    historique = new QTableWidget(0, 3, this);
    historique->setHorizontalHeaderLabels({tr("Heure"), tr("Article"), tr("Résultat")});
    historique->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    historique->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    historique->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    historique->verticalHeader()->hide();
    historique->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historique->setSelectionMode(QAbstractItemView::NoSelection);
    historique->setFixedHeight(120);
    hl->addWidget(th);
    hl->addWidget(historique);
    racine->addLayout(hl);

    // --- boutons
    auto *boutons = new QHBoxLayout;
    boutons->setContentsMargins(20, 0, 20, 0);
    btnVoir = new QPushButton(tr("Voir l'article"), this);
    btnFermer = new QPushButton(tr("Fermer"), this);
    boutons->addStretch();
    boutons->addWidget(btnVoir);
    boutons->addWidget(btnFermer);
    racine->addLayout(boutons);

    for (auto *b : {btnVoir, btnFermer}) {
        b->setAutoDefault(false);
        b->setCursor(Qt::PointingHandCursor);
    }
    connect(btnFermer, &QPushButton::clicked, this, [this] {
        hide();
        emit fermee();
    });
    connect(btnVoir, &QPushButton::clicked, this, [this] {
        hide();                          // libère l'écran pour montrer la fiche de l'article
        emit voirArticleDemande(idCourant);
    });

    chrono = new QTimer(this);
    chrono->setInterval(1000);
    connect(chrono, &QTimer::timeout, this, &AlerteArduino::actualiserDuree);
    clignotement = new QTimer(this);
    clignotement->setInterval(500);
    connect(clignotement, &QTimer::timeout, this, [this] { phase = !phase; colorerEntete(phase, false); });
    fermetureAuto = new QTimer(this);
    fermetureAuto->setSingleShot(true);
    connect(fermetureAuto, &QTimer::timeout, this, &QDialog::hide);

    colorerEntete(true, false);
}

void AlerteArduino::colorerEntete(bool rouge, bool resolue)
{
    const char *fond = resolue ? "#2e7d4f" : (rouge ? "#b83232" : "#8e1f1f");
    entete->setStyleSheet(QStringLiteral("QFrame{background:%1;}").arg(QLatin1String(fond)));
}

void AlerteArduino::declencher(int idArticle, const QString &nom)
{
    if (active)
        return;
    active = true;
    idCourant = idArticle;
    debut = QDateTime::currentDateTime();
    fermetureAuto->stop();

    icone->setText(QStringLiteral("⚠"));
    titre->setText(tr("ALERTE CONVOYEUR"));
    sousTitre->setText(tr("Problème avec l'article %1").arg(idArticle >= 0 ? tr("ID %1").arg(idTexte(idArticle)) : QString()));
    lblArticle->setText(idTexte(idArticle));
    lblNom->setText(nom.isEmpty() ? QStringLiteral("—") : nom);
    lblHeure->setText(debut.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")));
    lblEtat->setText(tr("🔔 Buzzer actif — convoyeur arrêté"));
    lblEtat->setStyleSheet(QStringLiteral("font-size:15px;font-weight:700;color:#b83232;"));
    consigne->setText(tr("Aucun article détecté depuis 7 secondes. Vérifiez le convoyeur, puis replacez un article "
                         "devant le capteur : l'alarme s'arrêtera et le convoyeur redémarrera."));
    btnVoir->setEnabled(idArticle >= 0);

    int ligne = 0;
    historique->insertRow(ligne);
    historique->setItem(ligne, 0, new QTableWidgetItem(debut.toString(QStringLiteral("HH:mm:ss"))));
    historique->setItem(ligne, 1, new QTableWidgetItem(idArticle >= 0 ? idTexte(idArticle) + (nom.isEmpty() ? QString() : QStringLiteral(" · ") + nom) : QStringLiteral("—")));
    historique->setItem(ligne, 2, new QTableWidgetItem(tr("En cours…")));

    actualiserDuree();
    chrono->start();
    clignotement->start();
    colorerEntete(true, false);

    adjustSize();
    if (auto *p = parentWidget())
        move(p->mapToGlobal(p->rect().center()) - rect().center());
    show();
    raise();
    activateWindow();
}

void AlerteArduino::resoudre()
{
    if (!active)
        return;
    active = false;
    chrono->stop();
    clignotement->stop();
    const qint64 s = debut.secsTo(QDateTime::currentDateTime());
    const QString duree = QStringLiteral("%1:%2").arg(s / 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0'));

    colorerEntete(false, true);
    icone->setText(QStringLiteral("✔"));
    titre->setText(tr("ALERTE RÉSOLUE"));
    sousTitre->setText(tr("Un article a été détecté, le convoyeur a redémarré."));
    lblEtat->setText(tr("✔ Résolue — alarme terminée"));
    lblEtat->setStyleSheet(QStringLiteral("font-size:15px;font-weight:700;color:#2e7d4f;"));
    lblDuree->setText(duree);
    if (historique->rowCount() > 0)
        historique->item(0, 2)->setText(tr("Résolue (%1)").arg(duree));
    fermetureAuto->start(5000);
}

void AlerteArduino::actualiserDuree()
{
    const qint64 s = debut.secsTo(QDateTime::currentDateTime());
    lblDuree->setText(QStringLiteral("%1:%2").arg(s / 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0')));
}
