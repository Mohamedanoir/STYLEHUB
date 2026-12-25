
// Exercise the real export action against a private in-memory database.
// Only the operating-system path chooser is replaced with a deterministic test path.
#include <QFileDialog>
class PdfTestFileDialog : public QFileDialog {
public:
    static QString destination;
    static int requests;
    static QString getSaveFileName(QWidget *, const QString &, const QString &, const QString &) {
        ++requests;
        return destination;
    }
};
QString PdfTestFileDialog::destination;
int PdfTestFileDialog::requests=0;
#define QFileDialog PdfTestFileDialog
#define main originalApplicationMain
#include "../src/machine.cpp"
#undef main
#undef QFileDialog
#include <QFontDatabase>
#include <QPdfDocument>
#include <QPdfSelection>
#include <QTest>
#include <QTimer>
#include <cstdlib>

class IgnoreFileUrls : public QObject {
    Q_OBJECT
public slots:
    void ignore(const QUrl &) {}
};

static void require(bool ok, const QString &message) {
    if (!ok) { qCritical().noquote() << message; std::exit(1); }
}

static void schema() {
    const auto db=QSqlDatabase::database();
    require(db.driverName()=="QSQLITE" && db.databaseName()==":memory:", "Private test database required");
    QSqlQuery q;
    require(q.exec("PRAGMA foreign_keys=ON"),q.lastError().text());
    for (const QString &sql : {
        QStringLiteral("CREATE TABLE machine (ID_Machine TEXT PRIMARY KEY, Nom_Machine TEXT, Type_Machine TEXT, Etat TEXT, Date_Prochaine_Maintenance TEXT, Photo TEXT, Heures_Fonctionnement REAL, Pieces_Produites INTEGER, Heures_Arret REAL)"),
        QStringLiteral("CREATE TABLE releve_machine (ID_Releve INTEGER PRIMARY KEY, ID_Machine TEXT, Date_Releve TEXT, Heures_Planifiees REAL, Heures_Fonctionnement REAL, Heures_Arret REAL, Quantite_Produite INTEGER, Objectif_Production INTEGER, Cause_Arret TEXT)"),
        QStringLiteral("CREATE TABLE maintenance (ID_Maintenance INTEGER PRIMARY KEY, ID_Machine TEXT, Date_Prevue TEXT, Type_Intervention TEXT, Priorite INTEGER, Duree_Estimee_Heures REAL, Statut TEXT, Description TEXT, FOREIGN KEY(ID_Machine) REFERENCES machine(ID_Machine) ON DELETE CASCADE)")})
        require(q.exec(sql), q.lastError().text());
}

static QList<Machine> fixtures(int count, bool longNames) {
    QSqlQuery clear;
    require(clear.exec("DELETE FROM machine"),clear.lastError().text());
    QList<Machine> result;
    for (int n=1; n<=count; ++n) {
        Machine m;
        m.id=QStringLiteral("MCH%1").arg(n,3,10,QLatin1Char('0'));
        if (longNames && n==count) m.id=QStringLiteral("MCH2147483647");
        const QString marker=QStringLiteral("REC%1").arg(n,3,10,QLatin1Char('0'));
        m.nom=marker+QStringLiteral(" Machine de couture");
        if (longNames && n%7==0) m.nom=marker+QString(194, QLatin1Char('W'));
        else if (longNames) m.nom+=QStringLiteral(" industrielle avec entretien préventif et contrôle de production");
        m.type=typesMachine().at((n-1)%typesMachine().size());
        m.etat=n%3==0?Etat::indisponible():n%3==1?Etat::disponible():Etat::maintenance();
        m.prochaineMaintenance=QDate(2027,1,20).addDays(n);
        m.heuresFonctionnement=80+n;
        m.piecesProduites=420+n;
        m.heuresArret=6+n;
        QString error;
        require(Database::insert(m,&error),error);
        result.append(m);
    }
    return result;
}

static void exportCase(const QString &path, const QList<Machine> &expected, bool multiPage) {
    QStringList errors;
    MachinesPage page;
    page.resize(1300,1000);
    page.show();
    QCoreApplication::processEvents();
    auto *search=page.findChild<QLineEdit *>("lineSearch");
    auto *table=page.findChild<QTableWidget *>("tableMachines");
    auto *button=page.findChild<QPushButton *>("btnExport");
    require(search && table && button,"Export controls");
    if (!expected.isEmpty()) {
        search->setText(QStringLiteral("REC001"));
        require(table->rowCount()==1,"Search must restrict the visible table to one record");
    }
    QTimer errorCloser;
    QObject::connect(&errorCloser,&QTimer::timeout,[&errors] {
        if (auto *message=qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            errors.append(message->text());message->accept();
        }
    });
    errorCloser.start(50);
    PdfTestFileDialog::destination=path;
    const int previousRequests=PdfTestFileDialog::requests;
    button->click();
    errorCloser.stop();
    require(PdfTestFileDialog::requests==previousRequests+1,"Export action requests the output path");
    require(errors.isEmpty(),errors.join('\n'));
    require(QFileInfo::exists(path),"Export must create a PDF");
    QPdfDocument pdf(nullptr);
    require(pdf.load(path)==QPdfDocument::Error::None,"PDF must load in an independent reader");
    require(pdf.pageCount()>0,"At least one PDF page");
    if (multiPage) require(pdf.pageCount()>1,"Large inventory must span multiple pages");
    QStringList pageTexts;
    for (int pageIndex=0;pageIndex<pdf.pageCount();++pageIndex) {
        const QString text=pdf.getAllText(pageIndex).text();
        pageTexts.append(text);
        require(text.contains(QStringLiteral("FashionNova")),"Brand header on every page");
        require(text.contains(QStringLiteral("Nom de la machine")),"Table header on every page");
        require(text.contains(QStringLiteral("Page %1 / %2").arg(pageIndex+1).arg(pdf.pageCount())),"Page numbering");
        require(pdf.pagePointSize(pageIndex).width()>pdf.pagePointSize(pageIndex).height(),"Landscape page");
        const QImage rendered=pdf.render(pageIndex,QSize(1684,1190));
        require(!rendered.isNull(),"PDF must render");
        QImage preview(rendered.size(), QImage::Format_RGB32);
        preview.fill(Qt::white);
        { QPainter background(&preview); background.drawImage(0,0,rendered); }
        const QString png=path.left(path.size()-4)+QStringLiteral("-page-%1.png").arg(pageIndex+1);
        require(preview.save(png),"Rendered preview must save");
    }
    for (int n=0;n<expected.size();++n) {
        const Machine &m=expected.at(n);
        const QString marker=QStringLiteral("REC%1").arg(n+1,3,10,QLatin1Char('0'));
        int occurrences=0;
        for (const QString &text:pageTexts) {
            if (!text.contains(m.id)) continue;
            ++occurrences;
            require(text.contains(marker),QStringLiteral("Name and full ID on the same page: %1").arg(m.id));
            require(text.contains(m.prochaineMaintenance.toString("dd/MM/yyyy")),QStringLiteral("Date and ID on the same page: %1").arg(m.id));
        }
        require(occurrences==1,QStringLiteral("Full ID appears once without wrapping: %1").arg(m.id));
    }
    if (expected.isEmpty()) require(pageTexts.join('\n').contains(QStringLiteral("Aucune machine")),"Empty inventory message");
    qInfo().noquote()<<"PASS"<<QFileInfo(path).fileName()<<"records="<<expected.size()<<"pages="<<pdf.pageCount();
}


static void checkBusinessRules() {
    Machine a; a.id="MCH001"; a.nom="Machine A"; a.type="Couture";
    a.heuresFonctionnement=8; a.heuresArret=2; a.piecesProduites=80;
    Machine b=a; b.id="MCH002"; b.nom="Machine B"; b.type="Coupe";
    b.heuresFonctionnement=4; b.heuresArret=6; b.piecesProduites=20;
    Machine zero; zero.type="Repassage";
    const auto performance=Metier::performanceParType({a,b,zero},{});
    require(performance.size()==2,"Zero-hour types omitted from performance");
    require(performance.first().type=="Couture" && qAbs(performance.first().score-90.0)<0.001,"Performance: 80 percent availability and 100 percent relative output give 90");
    require(performance.last().type=="Coupe" && qAbs(performance.last().score-45.0)<0.001,"Performance: 40 percent availability and 50 percent relative output give 45");
    const QDate monday(2027,1,4);
    a.etat=Etat::indisponible();a.prochaineMaintenance=monday.addDays(14);
    b.type="Couture";b.prochaineMaintenance=monday.addDays(-2);
    Machine c=a;c.id="MCH003";c.nom="Machine C";c.type="Coupe";c.etat=Etat::disponible();c.prochaineMaintenance=monday.addDays(5);
    Machine d=a;d.id="MCH004";d.nom="Machine D";d.type="Finition";d.heuresFonctionnement=0;d.heuresArret=0;
    Metier::Performance good;good.type="Coupe";good.score=100;
    MaintenanceRecord prior;prior.id=1;prior.machineId=a.id;prior.estimatedHours=8;
    const auto plan=Metier::planifierMaintenances({a,b,c,d},{good},{prior},monday);
    require(plan.size()==4,"Every machine in optimized plan");
    QMap<QString,QDate> dates;QMap<QDate,double> hours;QSet<QString> occupiedSlots;
    for (const auto &r:plan) {
        dates[r.id]=r.proposee;hours[r.proposee]+=r.dureeEstimee;
        require(Metier::estJourOuvrable(r.proposee),"No maintenance on weekends");
        const QString key=r.type+r.proposee.toString(Qt::ISODate);
        require(!occupiedSlots.contains(key),"No simultaneous maintenance of the same type");occupiedSlots.insert(key);
    }
    require(dates.value(a.id)==monday,"Unavailable machine prioritized");
    require(dates.value(b.id)>monday,"Same-type conflict postponed");
    require(dates.value(d.id)==monday.addDays(1),"Eight-hour daily capacity enforced");
    require(dates.value(c.id)==monday.addDays(7),"Saturday maintenance postponed to Monday");
    for (double h:hours) require(h<=8.0,"Daily capacity never exceeds eight hours");
    QString error;
    Machine invalid=a;invalid.nom="";require(!Database::insert(invalid,&error),"Empty machine name rejected");
    require(Database::insert(a,&error),error);
    a.nom="Machine A Modifiee";require(Database::update(a,&error),error);
    require(Database::all(&error).first().nom==a.nom,"Machine update persisted");
    MaintenanceRecord first;first.machineId=a.id;first.plannedDate=monday.addDays(2);
    require(Database::applyMaintenancePlan({first},&error),error);
    require(Database::all(&error).first().prochaineMaintenance==first.plannedDate,"Plan date saved on machine");
    const int historyCount=Database::allMaintenanceRecords().size();
    MaintenanceRecord changed=first;changed.plannedDate=monday.addDays(3);
    MaintenanceRecord missing=changed;missing.machineId="MCH999";
    require(!Database::applyMaintenancePlan({changed,missing},&error),"Missing machine rejects entire plan");
    require(Database::all(&error).first().prochaineMaintenance==first.plannedDate,"Failed transaction preserves original date");
    require(Database::allMaintenanceRecords().size()==historyCount,"Failed transaction preserves history");
    require(Database::remove(a.id,&error),error);
    require(Database::all(&error).isEmpty() && Database::allMaintenanceRecords().isEmpty(),"Delete test machine and its maintenance history");
    qInfo("PASS: CRUD, validation, performance calculation, priorities, weekends, conflicts, capacity and transaction rollback (SQLite)");
}

int main(int argc,char **argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    QTimer::singleShot(180000,[]{qFatal("PDF test watchdog expired");});
    for (const char *font : {"segoeui.ttf","segoeuib.ttf","segoeuii.ttf","seguisym.ttf","consola.ttf"}) {
        const QString file="C:/Windows/Fonts/"+QString::fromLatin1(font);
        if (QFileInfo::exists(file)) QFontDatabase::addApplicationFont(file);
    }
    app.setFont(QFont(QStringLiteral("Segoe UI"),10));
    IgnoreFileUrls block;
    QDesktopServices::setUrlHandler("file",&block,"ignore");
    QSqlDatabase db=QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(":memory:");require(db.open(),db.lastError().text());schema();
    const QString output=argc>1?QString::fromLocal8Bit(argv[1]):QDir::currentPath()+"/pdf-results";
    require(QDir().mkpath(output),"Output folder");
    checkBusinessRules();
    exportCase(output+"/inventory-10.pdf",fixtures(10,false),false);
    exportCase(output+"/inventory-75.pdf",fixtures(75,true),true);
    exportCase(output+"/inventory-empty.pdf",fixtures(0,false),false);
    QDesktopServices::unsetUrlHandler("file");
    qInfo("PASS: unfiltered export, whole rows, full identifiers, repeated headers, page numbering, empty inventory and rendering");
    return 0;
}
#include "pdf_export_test.moc"
