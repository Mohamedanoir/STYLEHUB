#include "logindialog.h"
#include "faceconnexion.h"
#include "voixconnexion.h"
#include "ui_logindialog.h"

#include <QFile>
#include <QAction>
#include <QApplication>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QGuiApplication>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QScreen>
#include <QSettings>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::LoginDialog)
{
    ui->setupUi(this);
    setObjectName(QStringLiteral("LoginDialog"));
    setWindowTitle(QStringLiteral("FashionNova — Connexion employé"));
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setSizeGripEnabled(false);

    const QScreen *screen = QGuiApplication::primaryScreen();
    if (screen) {
        const QRect available = screen->availableGeometry();
        const int width = qMin(1536, available.width() - 32);
        const int height = qMin(790, available.height() - 24);
        resize(qMax(1200, width), qMax(680, height));
        move(available.center() - rect().center());
    } else {
        resize(1536, 790);
    }

    QFile styleFile(QStringLiteral(":/employes/style.qss"));
    if (styleFile.open(QFile::ReadOnly | QFile::Text))
        setStyleSheet(QString::fromUtf8(styleFile.readAll()) +
                      QStringLiteral("\nQDialog#LoginDialog{background-color:#F4EBDF;}"));

    ui->lblLogin->setText(tr("Identifiant de connexion"));
    ui->loginEdit->setPlaceholderText(tr("nom.prenom 251fsh0001"));
    ui->roleCombo->setCurrentIndex(-1);

    ajouterIcone(ui->loginEdit, QStringLiteral(":/employes/images/utilisateur.png"), true);
    ajouterIcone(ui->motDePasseEdit, QStringLiteral(":/employes/images/cadenas.png"), true);
    auto *showPassword = new QAction(QIcon(QStringLiteral(":/employes/images/oeil.png")),
                                     QStringLiteral("Afficher le mot de passe"), ui->motDePasseEdit);
    ui->motDePasseEdit->addAction(showPassword, QLineEdit::TrailingPosition);
    connect(showPassword, &QAction::triggered, this, [this, showPassword] {
        const bool show = ui->motDePasseEdit->echoMode() == QLineEdit::Password;
        ui->motDePasseEdit->setEchoMode(show ? QLineEdit::Normal : QLineEdit::Password);
        showPassword->setToolTip(show ? QStringLiteral("Masquer le mot de passe")
                                      : QStringLiteral("Afficher le mot de passe"));
    });
    ui->btnConnecter->setIcon(QIcon(QStringLiteral(":/employes/images/fleche.png")));
    ui->btnConnecter->setIconSize(QSize(22, 22));
    ui->btnConnecter->setText(ui->btnConnecter->text() + QStringLiteral("   "));

    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 8);
    shadow->setColor(QColor(15, 27, 46, 70));
    ui->btnConnecter->setGraphicsEffect(shadow);

    QSettings settings;
    const QString savedId = settings.value(QStringLiteral("login/employeeId")).toString();
    ui->loginEdit->setText(savedId);
    ui->checkSouvenir->setChecked(!savedId.isEmpty());

    connect(ui->btnConnecter, &QPushButton::clicked,
            this, &LoginDialog::tenterConnexion);
    connect(ui->loginEdit, &QLineEdit::returnPressed,
            this, &LoginDialog::tenterConnexion);
    connect(ui->motDePasseEdit, &QLineEdit::returnPressed,
            this, &LoginDialog::tenterConnexion);
    connect(ui->btnMotDePasseOublie, &QPushButton::clicked,
            this, &LoginDialog::motDePasseOublie);

    auto *actionsVisage = new QHBoxLayout;
    auto *face = new QPushButton(tr("Connexion par visage"), this);
    auto *inscription = new QPushButton(tr("Enregistrer mon visage"), this);
    for (auto *bouton : {face, inscription}) {
        bouton->setAutoDefault(false);
        bouton->setStyleSheet(QStringLiteral(
            "QPushButton{color:#1a2840;border:1px solid #bd9861;border-radius:8px;padding:9px;}"
            "QPushButton:hover{background:#eadcc9;}"));
        actionsVisage->addWidget(bouton);
    }
    ui->formLayout->insertLayout(ui->formLayout->indexOf(ui->btnConnecter) + 1, actionsVisage);
    auto *actionsVoix = new QHBoxLayout;
    auto *voix = new QPushButton(tr("Connexion par voix"), this);
    auto *enregistrerVoix = new QPushButton(tr("Enregistrer ma voix"), this);
    for (auto *bouton : {voix, enregistrerVoix}) {
        bouton->setAutoDefault(false);
        bouton->setStyleSheet(face->styleSheet());
        actionsVoix->addWidget(bouton);
    }
    ui->formLayout->insertLayout(ui->formLayout->indexOf(ui->btnConnecter) + 2, actionsVoix);
    connect(voix, &QPushButton::clicked, this, [this] {
        const auto identifiant = ui->loginEdit->text().simplified().toCaseFolded();
        for (const auto &employe : Employe::afficher()) {
            if (identifiant == employe.identifiantConnexion() || identifiant == employe.code()) {
                if (verifierRole(employe) && verifierVoix(this, employe, false))
                    activerConnexion(employe);
                return;
            }
        }
        QMessageBox::warning(this, tr("Connexion vocale"), tr("Saisissez l’identifiant de votre compte."));
    });
    connect(enregistrerVoix, &QPushButton::clicked, this, [this] {
        Employe employe;
        QString erreur;
        if (!Employe::authentifier(ui->loginEdit->text(), ui->motDePasseEdit->text(), &employe, &erreur)) {
            QMessageBox::warning(this, tr("Enregistrer ma voix"), erreur);
            return;
        }
        if (verifierRole(employe) && verifierVoix(this, employe, true)) {
            ui->motDePasseEdit->clear();
            QMessageBox::information(this, tr("Connexion vocale"), tr("Votre voix témoin a été enregistrée."));
        }
    });
    connect(face, &QPushButton::clicked, this, [this] {
        Employe employe;
        if (ouvrirConnexionVisage(this, &employe))
            activerConnexion(employe);
    });
    connect(inscription, &QPushButton::clicked, this, [this] {
        Employe employe;
        QString erreur;
        if (!Employe::authentifier(ui->loginEdit->text(), ui->motDePasseEdit->text(),
                                  &employe, &erreur)) {
            QMessageBox::warning(this, tr("Enregistrer mon visage"), erreur);
            return;
        }
        if (verifierRole(employe) && ouvrirConnexionVisage(this, nullptr, &employe)) {
            ui->motDePasseEdit->clear();
            QMessageBox::information(this, tr("Face ID"), tr("L’image témoin de votre compte a été enregistrée."));
        }
    });
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

const Employe &LoginDialog::employeConnecte() const
{
    return m_employe;
}

void LoginDialog::reinitialiser()
{
    ui->motDePasseEdit->clear();
    ui->loginEdit->setFocus();
}

void LoginDialog::tenterConnexion()
{
    QString erreur;
    Employe employe;
    if (!Employe::authentifier(ui->loginEdit->text(),
                              ui->motDePasseEdit->text(),
                              &employe, &erreur)) {
        QMessageBox::warning(this, QStringLiteral("Connexion refusée"), erreur);
        ui->motDePasseEdit->selectAll();
        ui->motDePasseEdit->setFocus();
        return;
    }

    activerConnexion(employe);
}

void LoginDialog::activerConnexion(const Employe &employe)
{
    if (!verifierRole(employe))
        return;

    QSettings settings;
    if (ui->checkSouvenir->isChecked())
        settings.setValue(QStringLiteral("login/employeeId"), employe.identifiantConnexion());
    else
        settings.remove(QStringLiteral("login/employeeId"));

    m_employe = employe;
    accept();
}

bool LoginDialog::verifierRole(const Employe &employe)
{
    if (ui->roleCombo->currentIndex() < 0
        || ui->roleCombo->currentText().compare(employe.poste.simplified(), Qt::CaseInsensitive) == 0)
        return true;

    QMessageBox::warning(this, tr("Rôle incorrect"),
                         tr("Le rôle sélectionné ne correspond pas au poste de votre compte."));
    ui->roleCombo->setFocus();
    return false;
}

void LoginDialog::motDePasseOublie()
{
    QMessageBox::information(this, QStringLiteral("Mot de passe"),
        QStringLiteral("Contactez le responsable pour réinitialiser votre mot de passe."));
}

void LoginDialog::ajouterIcone(QWidget *champ, const QString &image, bool aGauche)
{
    auto *icone = new QLabel(champ);
    icone->setPixmap(QPixmap(image).scaled(24, 24, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));
    icone->setAttribute(Qt::WA_TransparentForMouseEvents, aGauche);
    icone->setStyleSheet(QStringLiteral("background:transparent;border:none;"));
    if (!aGauche)
        icone->setCursor(Qt::PointingHandCursor);

    auto *layout = qobject_cast<QHBoxLayout *>(champ->layout());
    if (!layout) {
        layout = new QHBoxLayout(champ);
        layout->setContentsMargins(22, 0, 22, 0);
        layout->addStretch();
    }
    if (aGauche)
        layout->insertWidget(0, icone);
    else
        layout->addWidget(icone);
}
