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
#include <QToolTip>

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
    if (cle == QStringLiteral("manouba")) return QStringLiteral("manubah");
    return cle;
}
}

CarteCommandes::CarteCommandes(QWidget *parent)
    : QWidget(parent), centre(projeter(34.5, 9.6) * (1 << 7))
{
    setFixedHeight(440);
    setCursor(Qt::OpenHandCursor);
    setMouseTracking(true);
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
    statutItineraire = new QLabel(this);
    statutItineraire->setStyleSheet("background:white; color:#082849; padding:4px 7px;");
    statutItineraire->hide();
    layout->addWidget(statutItineraire, 1, 1, Qt::AlignRight | Qt::AlignTop);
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

void CarteCommandes::afficherItineraire(double latitude, double longitude)
{
    const auto numero = ++numeroItineraire;
    itineraire.clear();
    statutItineraire->setText(tr("Calcul de l’itinéraire…"));
    statutItineraire->show();
    update();

    const auto url = QStringLiteral("https://router.project-osrm.org/route/v1/driving/"
                                    "10.2333,36.8333;%1,%2?overview=full&geometries=geojson")
        .arg(longitude, 0, 'f', 6).arg(latitude, 0, 'f', 6);
    QNetworkRequest requete{QUrl(url)};
    requete.setTransferTimeout(15000);
    requete.setRawHeader("User-Agent", "STYLEHUB-FashioNova/1.0");
    auto *reponse = reseau.get(requete);
    connect(reponse, &QNetworkReply::finished, this, [this, reponse, numero] {
        reponse->deleteLater();
        if (numero != numeroItineraire)
            return;
        const auto trajet = QJsonDocument::fromJson(reponse->readAll()).object()
            .value("routes").toArray().at(0).toObject();
        const auto coords = trajet.value("geometry").toObject().value("coordinates").toArray();
        if (reponse->error() != QNetworkReply::NoError || coords.size() < 2) {
            statutItineraire->setText(tr("Itinéraire routier indisponible"));
            return;
        }
        for (const auto &coordonnee : coords) {
            const auto point = coordonnee.toArray();
            itineraire.append(projeter(point.at(1).toDouble(), point.at(0).toDouble()));
        }
        const auto limites = itineraire.boundingRect();
        zoom = 14;
        while (zoom > 5 && (limites.width() * (1 << zoom) > width() - 90
                            || limites.height() * (1 << zoom) > height() - 90))
            --zoom;
        centre = limites.center() * (1 << zoom);
        statutItineraire->setText(tr("%1 km · %2 min")
            .arg(trajet.value("distance").toDouble() / 1000, 0, 'f', 1)
            .arg(qRound(trajet.value("duration").toDouble() / 60)));
        update();
    });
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
    int maximum = 0;
    for (int count : commandesParRegion) maximum = qMax(maximum, count);
    const auto couleurRegion = [maximum](int count) {
        if (count == 0) return QColor("#ffffff");
        const double ratio = double(count) / qMax(1, maximum);
        if (ratio >= 0.80) return QColor("#082849");
        if (ratio >= 0.55) return QColor("#1b5fa7");
        if (ratio >= 0.30) return QColor("#d8a64b");
        if (ratio >= 0.10) return QColor("#e5c378");
        return QColor("#93c5fd");
    };
    for (auto it = regions.cbegin(); it != regions.cend(); ++it) {
        const int count = commandesParRegion.value(it.key());
        QColor fill = couleurRegion(count);
        fill.setAlpha(count > 0 ? 205 : 45);
        QPen outline(count > 0 && count == maximum ? QColor("#d8a64b") : QColor("#94a3b8"));
        outline.setCosmetic(true);
        outline.setWidthF(count > 0 && count == maximum ? 3.0 : 1.0);
        peintre.setPen(outline);
        peintre.setBrush(fill);
        peintre.drawPath(it.value());
    }
    peintre.restore();

    if (!itineraire.isEmpty()) {
        QPolygonF trace;
        trace.reserve(itineraire.size());
        for (const auto &point : itineraire)
            trace.append(point * dimension - origine);
        peintre.setPen(QPen(Qt::white, 8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        peintre.drawPolyline(trace);
        peintre.setPen(QPen(QColor("#1565c0"), 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        peintre.drawPolyline(trace);
    }

    auto marqueur = [&](double latitude, double longitude, const QColor &couleur) {
        const auto point = projeter(latitude, longitude) * dimension - origine;
        QPainterPath pin;
        pin.moveTo(point);
        pin.cubicTo(point + QPointF(-4, -7), point + QPointF(-12, -13), point + QPointF(-12, -21));
        pin.cubicTo(point + QPointF(-12, -37), point + QPointF(12, -37), point + QPointF(12, -21));
        pin.cubicTo(point + QPointF(12, -13), point + QPointF(4, -7), point);
        peintre.setPen(QPen(Qt::white, 2));
        peintre.setBrush(couleur);
        peintre.drawPath(pin);
        peintre.setPen(Qt::NoPen);
        peintre.setBrush(Qt::white);
        peintre.drawEllipse(point + QPointF(0, -22), 4.5, 4.5);
    };
    marqueur(36.8333, 10.2333, QColor("#082849"));
    for (const auto &commande : marqueurs) {
        const auto objet = commande.toObject();
        const auto statut = objet.value("status").toString();
        const QColor couleur = statut.contains(QStringLiteral("Annul"), Qt::CaseInsensitive) ? QColor("#dc2626")
            : statut.contains(QStringLiteral("Livr"), Qt::CaseInsensitive) ? QColor("#10b981")
            : statut.contains(QStringLiteral("cours"), Qt::CaseInsensitive) ? QColor("#f59e0b") : QColor("#2563eb");
        marqueur(objet.value("lat").toDouble(), objet.value("lon").toDouble(), couleur);
    }

    // Same relative scale as the WebEngine map: zero to the current largest count.
    const QRectF legend(12, height() - 111, 296, 99);
    peintre.setPen(QPen(QColor("#dce2e9")));
    peintre.setBrush(Qt::white);
    peintre.drawRoundedRect(legend, 8, 8);
    peintre.setPen(QColor("#082849"));
    peintre.setFont(QFont("Segoe UI", 9, QFont::Bold));
    peintre.drawText(legend.adjusted(10, 7, -5, -65), Qt::AlignLeft | Qt::AlignVCenter,
                     tr("COMMANDES PAR GOUVERNORAT"));
    const QStringList palette = {"#ffffff", "#93c5fd", "#e5c378", "#d8a64b", "#1b5fa7", "#082849"};
    peintre.setFont(QFont("Segoe UI", 8));
    peintre.drawText(QRectF(legend.x()+10, legend.y()+36, 15, 16), "0");
    for (int i = 0; i < palette.size(); ++i) {
        peintre.setBrush(QColor(palette[i]));
        peintre.setPen(QColor("#cbd5e1"));
        peintre.drawRoundedRect(QRectF(legend.x()+28+i*26, legend.y()+34, 23, 14), 2, 2);
    }
    peintre.setPen(QColor("#082849"));
    peintre.drawText(QRectF(legend.x()+190, legend.y()+32, 95, 20), tr("Max : %1").arg(maximum));
    peintre.drawText(legend.adjusted(10, 57, -5, -3),
                     tr("Vert : livrée · Orange : en cours · Bleu : prête"));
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
    if (!glissement) {
        const QPointF origin = centre - QPointF(width()/2.0, height()/2.0);
        QStringList details;
        for (const auto &value : marqueurs) {
            const auto order = value.toObject();
            const auto point = projeter(order.value("lat").toDouble(), order.value("lon").toDouble()) * (1 << zoom) - origin;
            if (QRectF(point + QPointF(-14, -36), QSizeF(28, 38)).contains(event->position()))
                details << (order.value("id").toString() + " — " + order.value("name").toString()
                    + "\n" + order.value("address").toString() + "\n" + order.value("status").toString());
        }
        if (details.isEmpty()) {
            const auto world = (event->position() + origin) / (1 << zoom);
            for (auto it = regions.cbegin(); it != regions.cend(); ++it)
                if (it.value().contains(world)) {
                    details << tr("%1 : %2 commande(s)").arg(it.key()).arg(commandesParRegion.value(it.key()));
                    break;
                }
        }
        if (!details.isEmpty()) QToolTip::showText(event->globalPosition().toPoint(), details.join("\n\n"), this);
        else QToolTip::hideText();
        return;
    }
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
