#ifndef CARTECOMMANDES_H
#define CARTECOMMANDES_H

#include <QCache>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QPainterPath>
#include <QPixmap>
#include <QSet>
#include <QWidget>

class CarteCommandes : public QWidget
{
public:
    explicit CarteCommandes(QWidget *parent = nullptr);
    void actualiser(const QJsonArray &commandes);
    void localiserAtelier();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void changerZoom(int delta, const QPointF &ancre);
    void chargerTuile(const QString &cle);

    QNetworkAccessManager reseau;
    QCache<QString, QPixmap> tuiles{96};
    QSet<QString> enCours;
    QSet<QString> indisponibles;
    QHash<QString, QPainterPath> regions;
    QHash<QString, int> commandesParRegion;
    QJsonArray marqueurs;
    QPointF centre;
    QPointF dernierPoint;
    bool glissement = false;
    int zoom = 7;
};

#endif
