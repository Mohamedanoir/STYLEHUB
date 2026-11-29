#pragma once
#include <QtWidgets>
#include "article.h"

QT_BEGIN_NAMESPACE
namespace Ui{class ArticlesModuleWindow;}
QT_END_NAMESPACE


class ArticlesModuleWindow:public QMainWindow{
    Q_OBJECT
public:
    explicit ArticlesModuleWindow(QWidget *parent = nullptr, bool embedded = false);
    ~ArticlesModuleWindow();
private slots:
    void onAdd();void onMod();void onDel();
    void reset();void loadData();void refresh();void exportPdf();void onRow();void onImg();void stockAssistant();
private:
    void setImg(const QString&p);bool readForm(Article&a);void fill(const Article&a);void stats();
    Ui::ArticlesModuleWindow*ui;                 // généré depuis articlesmodulewindow.ui (Qt Designer)
    QString img;QVector<Article> A;QVector<int> view;int cur=-1;
};

