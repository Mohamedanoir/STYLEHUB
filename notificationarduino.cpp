#include "notificationarduino.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

static const char *STYLE_COMPTEUR =
    "QFrame#carte{background:#19283f;border:1px solid #C89538;border-radius:10px;}"
    "QFrame#carte QLabel{background:transparent;color:#F4EBDF;}";
static const char *STYLE_COMPTEUR_FLASH =
    "QFrame#carte{background:#2f4564;border:2px solid #E8B85A;border-radius:10px;}"
    "QFrame#carte QLabel{background:transparent;color:#FFFFFF;}";
static const char *STYLE_ALARME_A =
    "QFrame#carte{background:#8e1f1f;border:2px solid #ff6b6b;border-radius:10px;}"
    "QFrame#carte QLabel{background:transparent;color:#FFFFFF;}";
static const char *STYLE_ALARME_B =
    "QFrame#carte{background:#b83232;border:2px solid #ffd0d0;border-radius:10px;}"
    "QFrame#carte QLabel{background:transparent;color:#FFFFFF;}";
static const char *STYLE_INFO =
    "QFrame#carte{background:#F4EBDF;border:1px solid #C89538;border-radius:10px;}"
    "QFrame#carte QLabel{background:transparent;color:#082849;}";
static const char *STYLE_ERREUR =
    "QFrame#carte{background:#fff1d6;border:2px solid #c9821a;border-radius:10px;}"
    "QFrame#carte QLabel{background:transparent;color:#5a3500;}";

NotificationsArduino::NotificationsArduino(QWidget *parent) : QWidget(parent)
{
    auto *pile = new QVBoxLayout(this);
    pile->setContentsMargins(0, 0, 0, 0);
    pile->setSpacing(8);

    pile->addWidget(creerCarte(aTitre, aValeur, aDetail, carteAlarme));
    pile->addWidget(creerCarte(cTitre, cValeur, cDetail, carteCompteur));
    pile->addWidget(creerCarte(iTitre, iValeur, iDetail, carteInfo));
    cValeur->setStyleSheet(QStringLiteral("font-size:34px;font-weight:800;"));
    aValeur->setStyleSheet(QStringLiteral("font-size:15px;font-weight:700;"));
    iValeur->setStyleSheet(QStringLiteral("font-size:13px;font-weight:600;"));
    carteCompteur->setStyleSheet(QLatin1String(STYLE_COMPTEUR));
    carteInfo->setStyleSheet(QLatin1String(STYLE_INFO));
    carteAlarme->setStyleSheet(QLatin1String(STYLE_ALARME_A));
    carteAlarme->hide();
    carteCompteur->hide();
    carteInfo->hide();

    clignotement = new QTimer(this);
    clignotement->setInterval(500);
    connect(clignotement, &QTimer::timeout, this, [this] {
        phaseClignotement = !phaseClignotement;
        carteAlarme->setStyleSheet(QLatin1String(phaseClignotement ? STYLE_ALARME_B : STYLE_ALARME_A));
    });
    minuterieInfo = new QTimer(this);
    minuterieInfo->setSingleShot(true);
    connect(minuterieInfo, &QTimer::timeout, this, [this] { carteInfo->hide(); actualiserAffichage(); });
    flash = new QTimer(this);
    flash->setSingleShot(true);
    flash->setInterval(250);
    connect(flash, &QTimer::timeout, this, [this] { carteCompteur->setStyleSheet(QLatin1String(STYLE_COMPTEUR)); });

    parent->installEventFilter(this);
    hide();
}

QFrame *NotificationsArduino::creerCarte(QLabel *&titre, QLabel *&valeur, QLabel *&detail, QFrame *&carte)
{
    carte = new QFrame(this);
    carte->setObjectName(QStringLiteral("carte"));
    carte->setFixedWidth(330);
    auto *ligne = new QHBoxLayout(carte);
    ligne->setContentsMargins(14, 10, 8, 10);
    auto *corps = new QVBoxLayout;
    corps->setSpacing(2);
    titre = new QLabel(carte);
    titre->setStyleSheet(QStringLiteral("font-size:11px;font-weight:700;letter-spacing:1px;"));
    valeur = new QLabel(carte);
    valeur->setWordWrap(true);
    detail = new QLabel(carte);
    detail->setWordWrap(true);
    detail->setStyleSheet(QStringLiteral("font-size:12px;"));
    corps->addWidget(titre);
    corps->addWidget(valeur);
    corps->addWidget(detail);
    ligne->addLayout(corps, 1);

    auto *fermer = new QPushButton(QStringLiteral("×"), carte);
    fermer->setFixedSize(22, 22);
    fermer->setCursor(Qt::PointingHandCursor);
    fermer->setStyleSheet(QStringLiteral(
        "QPushButton{background:transparent;border:0;color:#bbb;font-size:18px;font-weight:700;}"
        "QPushButton:hover{color:#fff;}"));
    QFrame *cible = carte;
    connect(fermer, &QPushButton::clicked, this, [this, cible] {
        cible->hide();
        if (cible == carteAlarme) clignotement->stop();
        actualiserAffichage();
    });
    ligne->addWidget(fermer, 0, Qt::AlignTop);
    return carte;
}

void NotificationsArduino::afficherSession(int id, const QString &nom, int stock, bool existe)
{
    masquerAlarme();
    cTitre->setText(tr("CONVOYEUR · ARTICLE ID %1").arg(id, 2, 10, QLatin1Char('0')));
    cValeur->setText(QStringLiteral("0"));
    cDetail->setText(existe ? tr("%1 · stock Oracle : %2\nEn attente de détection…").arg(nom).arg(stock)
                            : tr("⚠ ID %1 absent de la table ARTICLES : le stock ne sera pas mis à jour.")
                                  .arg(id, 2, 10, QLatin1Char('0')));
    carteCompteur->show();
    actualiserAffichage();
}

void NotificationsArduino::afficherCompteur(int id, const QString &nom, int total, int stock)
{
    cTitre->setText(tr("CONVOYEUR · ARTICLE ID %1").arg(id, 2, 10, QLatin1Char('0')));
    cValeur->setText(QString::number(total));
    cDetail->setText(stock >= 0 ? tr("%1 · stock Oracle : %2\nArticles détectés (mise à jour instantanée)").arg(nom).arg(stock)
                                : tr("ID %1 absent de la table ARTICLES : stock non mis à jour.")
                                      .arg(id, 2, 10, QLatin1Char('0')));
    carteCompteur->setStyleSheet(QLatin1String(STYLE_COMPTEUR_FLASH));   // bref flash à chaque article
    flash->start();
    carteCompteur->show();
    actualiserAffichage();
}

void NotificationsArduino::afficherAlarme(int id, const QString &nom)
{
    const QString ident = id >= 0 ? tr("article ID %1").arg(id, 2, 10, QLatin1Char('0')) : tr("article");
    aTitre->setText(tr("⚠ ALERTE CONVOYEUR"));
    aValeur->setText(tr("Problème avec l'%1%2").arg(ident, nom.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(nom)));
    aDetail->setText(tr("Aucun article détecté depuis 7 s : buzzer actif, convoyeur arrêté. Vérifiez le convoyeur."));
    phaseClignotement = false;
    carteAlarme->setStyleSheet(QLatin1String(STYLE_ALARME_A));
    carteAlarme->show();
    clignotement->start();
    actualiserAffichage();
}

void NotificationsArduino::masquerAlarme()
{
    clignotement->stop();
    carteAlarme->hide();
    actualiserAffichage();
}

void NotificationsArduino::masquerCompteur()
{
    carteCompteur->hide();
    actualiserAffichage();
}

void NotificationsArduino::afficherInfo(const QString &message, bool erreur)
{
    iTitre->setText(erreur ? tr("ARDUINO · ATTENTION") : tr("ARDUINO"));
    iValeur->setText(message);
    iDetail->hide();
    carteInfo->setStyleSheet(QLatin1String(erreur ? STYLE_ERREUR : STYLE_INFO));
    carteInfo->show();
    minuterieInfo->start(erreur ? 8000 : 4000);
    actualiserAffichage();
}

void NotificationsArduino::actualiserAffichage()
{
    const bool visible = carteAlarme->isVisibleTo(this) || carteCompteur->isVisibleTo(this)
                         || carteInfo->isVisibleTo(this);
    if (!visible) {
        hide();
        return;
    }
    adjustSize();
    repositionner();
    show();
    raise();
}

void NotificationsArduino::repositionner()
{
    if (auto *p = parentWidget())
        move(p->width() - width() - 18, p->height() - height() - 18);
}

bool NotificationsArduino::eventFilter(QObject *objet, QEvent *evenement)
{
    if (objet == parentWidget() && (evenement->type() == QEvent::Resize || evenement->type() == QEvent::Show)
        && isVisible()) {
        adjustSize();
        repositionner();
        raise();
    }
    return QWidget::eventFilter(objet, evenement);
}
