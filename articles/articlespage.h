#pragma once
#include <QtWidgets>
#include "article.h"

QT_BEGIN_NAMESPACE
namespace Ui{class ArticlesPage;}
QT_END_NAMESPACE


class ArticlesPage:public QMainWindow{
    Q_OBJECT
public:
    explicit ArticlesPage(QWidget *parent = nullptr);
    ~ArticlesPage();
    void actualiser();
    void selectionnerArticle(int id);   // ouvre la fiche : sélectionne la ligne de l'article
    void actualiserStock();   // relit ARTICLES (appelé à chaque article compté par l'Arduino)
private slots:
    void onAdd();void onMod();void onDel();
    void reset();void loadData();void refresh();void exportPdf();void onRow();void onImg();void stockAssistant();
private:
    void setImg(const QString&p);bool readForm(Article&a);void fill(const Article&a);void stats();
    Ui::ArticlesPage*ui;                 // généré depuis mainwindow.ui (Qt Designer)
    QComboBox *maquettes = nullptr;
    QString img;QVector<Article> A;QVector<int> view;int cur=-1;
};
