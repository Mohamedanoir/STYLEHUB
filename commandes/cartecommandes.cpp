#include "cartecommandes.h"

#include <QDir>
#include <QFile>
#include <QGridLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMouseEvent>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QPainter>
#include <QStandardPaths>
#include <QToolButton>

#include <QWheelEvent>
#include <QtMath>

namespace {
constexpr int tailleTuile = 256;

QPointF projeter(double latitude, double longitude)
{
    const double radians = qDegreesToRadians(qBound(-85.05, latitude, 85.05));
    return {tailleTuile * (longitude + 180) / 360,
            tailleTuile * (1 - qLn(qTan(radians) + 1 / qCos(radians)) / 3.14159265358979323846) / 2};
}

QString cleRegion(const QString &nom)
{
    QString cle;
    for (const QChar lettre : nom.trimmed().normalized(QString::NormalizationForm_D).toLower()) {
        if (lettre.isLetterOrNumber()) cle += lettre;
    }
    return cle;
}
}

CarteCommandes::CarteCommandes(QWidget *parent)
    : QWidget(parent), centre(projeter(34.5, 9.6) * (1 << 7))
{
    setFixedHeight(440);
    setCursor(Qt::OpenHandCursor);
    setObjectName("carteCommandesIntegree");

    auto *cache = new QNetworkDiskCache(&reseau);
    cache->setCacheDirectory(QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation))
                             .filePath("cartes-commandes"));
    cache->setMaximumCacheSize(48 * 1024 * 1024);
    reseau.setCache(cache);

    QFile fichier(":/commandes/web/tunisia.js");
    if (fichier.open(QIODevice::ReadOnly)) {
        const QByteArray contenu = fichier.readAll();
        const auto geo = QJsonDocument::fromJson(contenu.mid(contenu.indexOf('{'),
                                            contenu.lastIndexOf('}') - contenu.indexOf('{') + 1));
        for (const auto &entite : geo.object().value("features").toArray()) {
            const auto objet = entite.toObject();
            const QString nom = objet.value("properties").toObject().value("adm2_name").toString();
            const auto geometrie = objet.value("geometry").toObject();
            const auto coords = geometrie.value("coordinates").toArray();
            const auto polygones = geometrie.value("type").toString() == "Polygon"
                ? QJsonArray{coords} : coords;
            QPainterPath trace;
            trace.setFillRule(Qt::OddEvenFill);
            for (const auto &polygone : polygones) {
                for (const auto &anneau : polygone.toArray()) {
                    QPolygonF points;
                    for (const auto &valeur : anneau.toArray()) {
                        const auto point = valeur.toArray();
                        points.append(projeter(point.at(1).toDouble(), point.at(0).toDouble()));
                    }
                    trace.addPolygon(points);
                    trace.closeSubpath();
                }
            }
            regions.insert(cleRegion(nom), trace);
        }
    }

    auto *layout = new QGridLayout(this);
    for (const int direction : {1, -1}) {
        auto *bouton = new QToolButton(this);
        bouton->setText(direction > 0 ? "+" : QStringLiteral("−"));
        bouton->setToolTip(direction > 0 ? tr("Agrandir la carte") : tr("Réduire la carte"));
        bouton->setFixedSize(30, 28);
        bouton->setStyleSheet("background:white; color:#082849; font-size:17px; font-weight:bold;");
        layout->addWidget(bouton, direction > 0 ? 0 : 1, 0, Qt::AlignLeft);
        connect(bouton, &QToolButton::clicked, this, [this, direction] {
            changerZoom(direction, rect().center());
        });
    }
    layout->setRowStretch(2, 1);
    layout->setColumnStretch(1, 1);
    auto *credit = new QLabel(
        QStringLiteral("© <a href='https://www.openstreetmap.org/copyright'>OpenStreetMap</a>"), this);
    credit->setOpenExternalLinks(true);
    credit->setStyleSheet("background:white; color:#082849; padding:2px 4px;");
    layout->addWidget(credit, 0, 1, Qt::AlignRight | Qt::AlignTop);
}

void CarteCommandes::actualiser(const QJsonArray &commandes)
{
    marqueurs = commandes;
    commandesParRegion.clear();
    for (const auto &commande : commandes) {
        const QString adresse = commande.toObject().value("address").toString();
        const QString region = cleRegion(adresse.section(',', 0, 0));
        if (!region.isEmpty()) ++commandesParRegion[region];
    }
    update();
}

void CarteCommandes::localiserAtelier()
{
    zoom = 11;
    centre = projeter(36.8333, 10.2333) * (1 << zoom);
    update();
}

void CarteCommandes::chargerTuile(const QString &cle)
{
    if (enCours.contains(cle) || indisponibles.contains(cle)) return;
    enCours.insert(cle);
    QNetworkRequest requete(QUrl("https://tile.openstreetmap.org/" + cle + ".png"));
    requete.setRawHeader("User-Agent", "STYLEHUB-FashioNova/1.0 (+https://github.com/Mohamedanoir/STYLEHUB)");
    auto *reponse = reseau.get(requete);
    connect(reponse, &QNetworkReply::finished, this, [this, reponse, cle] {
        enCours.remove(cle);
        QPixmap image;
        if (reponse->error() == QNetworkReply::NoError && image.loadFromData(reponse->readAll()))
            tuiles.insert(cle, new QPixmap(image));
        else
            indisponibles.insert(cle);
        reponse->deleteLater();
        update();
    });
}

void CarteCommandes::paintEvent(QPaintEvent *)
{
    QPainter peintre(this);
    peintre.fillRect(rect(), QColor("#cbdfe5"));
    const QPointF origine = centre - QPointF(width() / 2.0, height() / 2.0);
    const int dimension = 1 << zoom;
    for (int y = qFloor(origine.y() / tailleTuile); y * tailleTuile < origine.y() + height(); ++y) {
        if (y < 0 || y >= dimension) continue;
        for (int x = qFloor(origine.x() / tailleTuile); x * tailleTuile < origine.x() + width(); ++x) {
            const int longitude = (x % dimension + dimension) % dimension;
            const QString cle = QStringLiteral("%1/%2/%3").arg(zoom).arg(longitude).arg(y);
            const QPointF position = QPointF(x * tailleTuile, y * tailleTuile) - origine;
            if (const auto *image = tuiles.object(cle))
                peintre.drawPixmap(position, *image);
            else
                chargerTuile(cle);
        }
    }

    peintre.setRenderHint(QPainter::Antialiasing);
    peintre.save();
    peintre.translate(-origine);
    peintre.scale(dimension, dimension);
    QPen bord(QColor("#374151"));
    bord.setCosmetic(true);
    peintre.setPen(bord);
    for (auto it = regions.cbegin(); it != regions.cend(); ++it) {
        peintre.setBrush(commandesParRegion.value(it.key()) > 0 ? QColor(229, 177, 74, 155)
                                                              : QColor(250, 247, 227, 50));
        peintre.drawPath(it.value());
    }
    peintre.restore();

    auto marqueur = [&](double latitude, double longitude, const QColor &couleur) {
        const auto point = projeter(latitude, longitude) * dimension - origine;
        peintre.setPen(QPen(Qt::white, 2));
        peintre.setBrush(couleur);
        peintre.drawEllipse(point, 7, 7);
    };
    marqueur(36.8333, 10.2333, QColor("#082849"));
    for (const auto &commande : marqueurs) {
        const auto objet = commande.toObject();
        const auto statut = objet.value("status").toString();
        const QColor couleur = statut == QStringLiteral("Livrée") ? QColor("#10b981")
            : statut == QStringLiteral("En cours") ? QColor("#f59e0b") : QColor("#2563eb");
        marqueur(objet.value("lat").toDouble(), objet.value("lon").toDouble(), couleur);
    }
}

void CarteCommandes::changerZoom(int delta, const QPointF &ancre)
{
    const int nouveau = qBound(5, zoom + delta, 18);
    const QPointF decalage = ancre - QPointF(width() / 2.0, height() / 2.0);
    centre = (centre + decalage) * (double(1 << nouveau) / (1 << zoom)) - decalage;
    zoom = nouveau;
    update();
}

void CarteCommandes::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) return;
    dernierPoint = event->position();
    glissement = true;
    setCursor(Qt::ClosedHandCursor);
}

void CarteCommandes::mouseMoveEvent(QMouseEvent *event)
{
    if (!glissement) return;
    centre -= event->position() - dernierPoint;
    dernierPoint = event->position();
    update();
}

void CarteCommandes::mouseReleaseEvent(QMouseEvent *)
{
    glissement = false;
    setCursor(Qt::OpenHandCursor);
}

void CarteCommandes::wheelEvent(QWheelEvent *event)
{
    if (event->angleDelta().y() == 0) return;
    changerZoom(event->angleDelta().y() > 0 ? 1 : -1, event->position());
    event->accept();
}
