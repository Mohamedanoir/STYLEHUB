#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPixmap>
#include <QPointer>
#include <QString>
#include <QVector>
#include <QSet>
#include <functional>

#include "client.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class Employe;
class ArduinoConvoyeur;
class ArticlesPage;
class NotificationsArduino;
class AlerteArduino;
class EmployesPage;
class MachinesModulePage;
class DonutCard;
class EvolutionCard;
class TopCard;

struct Commande {
    QString numero, clientId, date, designation, statut;
    double montant = 0.0;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void definirSession(const Employe &employe);
    void definirArduino(ArduinoConvoyeur *arduino);   // notifications convoyeur sur tous les modules

signals:
    void deconnexionDemandee();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void ajouter();
    void modifier();
    void supprimer();
    void reinitialiser();
    void exporterPdf();
    void remplirFormulaire();
    void onFilterChanged();

private:
    QVector<Client> sortedFiltered() const;
    void refreshTable(const QString &keepId);
    void changeClientPage(int page);
    Client formData() const;

    bool valider(const Client &c, const QString &ancienId = QString());
    bool confirmerModification(const Client &ancien, const Client &nouveau);
    QString nextId() const;
    int selectedIndex() const;
    QString selectedId() const;
    int indexOfId(const QString &id) const;
    void status(const QString &text);
    void updateBanner();
    void updateStats();
    void updateStatsLayout();
    void refreshHistorique();

    QSet<int> modulesAutorises;
    std::function<void(int, const QString &)> naviguerModule;
    Ui::MainWindow *ui;
    EmployesPage *vueEmployes = nullptr;
    MachinesModulePage *vueMachines = nullptr;
    ArticlesPage *vueArticlesPage = nullptr;
    NotificationsArduino *notifArduino = nullptr;
    AlerteArduino *fenetreAlerte = nullptr;
    QPixmap bannerPix;
    DonutCard *statDonut = nullptr;
    EvolutionCard *statEvolution = nullptr;
    TopCard *statTop = nullptr;
    QVector<Client> clients;
    QVector<Commande> commandes;
    QVector<Client> view;
    int clientPage = 1;
};

#endif // MAINWINDOW_H
