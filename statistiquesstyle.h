#pragma once

#include <QColor>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QWidget>

namespace StatistiquesStyle {
inline QColor couleur(int index)
{
    static const QColor palette[] = {"#2563EB", "#F59E0B", "#10B981", "#082849",
                                     "#6DB6EE", "#C89642", "#64748B", "#93C5FD"};
    return palette[index % 8];
}

inline void animer(QWidget *graphique)
{
    auto *effet = qobject_cast<QGraphicsOpacityEffect *>(graphique->graphicsEffect());
    if (!effet) {
        if (graphique->graphicsEffect())
            return;
        effet = new QGraphicsOpacityEffect(graphique);
        graphique->setGraphicsEffect(effet);
    }
    auto *animation = effet->findChild<QPropertyAnimation *>(QStringLiteral("animationStatistiques"));
    if (!animation) {
        animation = new QPropertyAnimation(effet, "opacity", effet);
        animation->setObjectName(QStringLiteral("animationStatistiques"));
        animation->setDuration(520);
        animation->setStartValue(0.35);
        animation->setEndValue(1.0);
        animation->setEasingCurve(QEasingCurve::OutCubic);
    }
    animation->stop();
    animation->start();
}
}
