#ifndef STATSWIDGETS_H
#define STATSWIDGETS_H

#include <QFont>
#include <QPair>
#include <QStringList>
#include <QVector>
#include <QWidget>

// Carte de base : fond blanc arrondi + titre. Les 3 widgets en héritent.
class QPainter;
class QPushButton;
class QResizeEvent;

class StatCard : public QWidget
{
    Q_OBJECT
public:
    explicit StatCard(const QString &title, QWidget *parent = nullptr);

protected:
    // dessine la carte + le titre, renvoie la zone de contenu (sous le titre)
    QRectF paintFrame(QPainter &p) const;
    double scale() const { return qBound(0.75, qMin(width() / 310.0, height() / 205.0), 1.30); }
    QFont font(double pt, bool bold = false) const;

    QString m_title;
};

// 1) Répartition par type de client (anneau + légende)
class DonutCard : public StatCard
{
    Q_OBJECT
public:
    explicit DonutCard(QWidget *parent = nullptr);
    void setData(int standard, int vip, int premium);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    int m_std = 0, m_vip = 0, m_prem = 0;
};

// 2) Évolution mensuelle (courbe + aire)
class EvolutionCard : public StatCard
{
    Q_OBJECT
public:
    explicit EvolutionCard(QWidget *parent = nullptr);
    void setData(const QStringList &labels, const QVector<double> &values);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QStringList m_labels;
    QVector<double> m_values;
};

// 3) Classement de fidélité des clients (5 premières places + liste complète)
class TopCard : public StatCard
{
    Q_OBJECT
public:
    explicit TopCard(QWidget *parent = nullptr);
    // (nom complet, nombre de commandes)
    void setData(const QVector<QPair<QString, int>> &items);
    const QVector<QPair<QString, int>> &items() const { return m_items; }

signals:
    void voirPlusDemande();

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;

private:
    QVector<QPair<QString, int>> m_items;
    QPushButton *m_btnVoirPlus = nullptr;
};

#endif // STATSWIDGETS_H
