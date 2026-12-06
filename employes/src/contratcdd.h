#pragma once

#include <QColor>
#include <QFile>
#include <QIODevice>
#include <QPainter>
#include <QPainterPath>
#include <QPdfDocument>
#include <QPdfWriter>
#include <QRawFont>

inline bool creerContratCDD(QIODevice &sortie, const QString &nom,
                            const QString &naissance, const QString &poste)
{
    QPdfDocument modele;
    if (modele.load(QStringLiteral(":/employes/contrat-cdd-modele.pdf"))
            != QPdfDocument::Error::None || modele.pageCount() != 6)
        return false;
    QFile fichierPolice(QStringLiteral(":/employes/fonts/Jost-Regular.ttf"));
    if (!fichierPolice.open(QIODevice::ReadOnly))
        return false;
    const QRawFont police(fichierPolice.readAll(), 14.0);
    if (!police.isValid())
        return false;

    QPdfWriter document(&sortie);
    document.setResolution(216);
    const QSizeF taille = modele.pagePointSize(0);
    document.setPageSize(QPageSize(taille, QPageSize::Point));
    document.setPageMargins(QMarginsF());
    document.setTitle(QStringLiteral("Contrat de travail à durée déterminée - %1").arg(nom));
    QPainter peintre(&document);
    if (!peintre.isActive())
        return false;

    for (int page = 0; page < modele.pageCount(); ++page) {
        if (page > 0 && !document.newPage())
            return false;
        const QImage fond = modele.render(page, QSize(document.width(), document.height()));
        if (fond.isNull())
            return false;
        peintre.drawImage(0, 0, fond);
        peintre.save();
        // Positions relevées dans le modèle rendu à 95 dpi.
        const auto echelleX = document.width() / 786.0;
        const auto echelleY = document.height() / 1111.0;
        peintre.scale(echelleX, echelleY);
        const auto remplir = [&](const QRect &zone, const QString &valeur, Qt::Alignment position) {
            if (valeur.isEmpty())
                return;
            QColor couleur = fond.pixelColor(qRound((zone.right() - 2) * echelleX),
                                             qRound((zone.top() + 2) * echelleY));
            if (couleur.alpha() == 0)
                couleur = Qt::white;
            else
                couleur.setAlpha(255);
            peintre.fillRect(zone, couleur);
            const auto glyphes = police.glyphIndexesForString(valeur);
            const auto avances = police.advancesForGlyphIndexes(glyphes);
            QPainterPath texte;
            QPointF origine;
            for (qsizetype i = 0; i < glyphes.size(); ++i) {
                texte.addPath(police.pathForGlyph(glyphes[i]).translated(origine));
                origine += avances[i];
            }
            const QRectF limites = texte.boundingRect();
            const double largeur = qMin(1.0, (zone.width() - 4.0) / qMax(limites.width(), 1.0));
            peintre.save();
            peintre.translate(position == Qt::AlignHCenter ? zone.center().x() - limites.center().x() * largeur
                                                            : zone.left() + 2.0 - limites.left() * largeur,
                              zone.center().y() - limites.center().y());
            peintre.scale(largeur, 1);
            peintre.fillPath(texte, QColor("#555555"));
            peintre.restore();
        };
        if (page == 0) {
            remplir(QRect(401, 338, 256, 29), nom, Qt::AlignHCenter);
            remplir(QRect(284, 903, 383, 22), nom, Qt::AlignLeft);
            remplir(QRect(284, 928, 383, 22), naissance, Qt::AlignLeft);
        } else if (page == 2) {
            remplir(QRect(284, 308, 383, 22), poste, Qt::AlignLeft);
        } else if (page == 4) {
            remplir(QRect(397, 898, 250, 19), nom, Qt::AlignHCenter);
        }
        peintre.restore();
    }
    return peintre.end();
}
