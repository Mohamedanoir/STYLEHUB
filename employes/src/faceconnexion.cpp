#include "faceconnexion.h"

#include <QBuffer>
#include <QCamera>
#include <QCameraDevice>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QMessageBox>
#include <QPainter>
#include <QProcess>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>
#include <QVideoFrame>
#include <QVideoSink>
#include <QtEndian>
#include <array>
#include <cmath>
#include <cstring>

namespace {

using Visage = std::array<float, 128>;
// SFace uses cosine similarity. Keep a margin above its documented LFW
// benchmark threshold (0.363) and require the same match through the challenge.
constexpr double similariteMinimale = 0.55;

bool decoder(const QString &valeur, Visage &visage)
{
    const auto octets = QByteArray::fromBase64(valeur.toLatin1());
    if (octets.size() != static_cast<qsizetype>(visage.size() * sizeof(float)))
        return false;
    double norme = 0.0;
    for (size_t i = 0; i < visage.size(); ++i) {
        const quint32 bits = qFromLittleEndian<quint32>(octets.constData() + i * sizeof(float));
        std::memcpy(&visage[i], &bits, sizeof(float));
        if (!std::isfinite(visage[i]))
            return false;
        norme += visage[i] * visage[i];
    }
    return std::abs(norme - 1.0) <= 0.02;
}

struct Reference {
    qlonglong id;
    Visage visage;
};

bool references(QList<Reference> &resultat)
{
    QSqlQuery query;
    if (!query.exec(QStringLiteral(
            "SELECT ID_EMPLOYE, FACE_TEMPLATE FROM EMPLOYES WHERE FACE_TEMPLATE IS NOT NULL")))
        return false;
    while (query.next()) {
        Reference reference{query.value(0).toLongLong(), {}};
        if (decoder(query.value(1).toString(), reference.visage))
            resultat.append(reference);
    }
    return true;
}

bool enregistrer(qlonglong id, const QString &gabarit, const QString &image)
{
    if (id <= 0 || gabarit.isEmpty() || image.isEmpty() || image.size() > 4000)
        return false;
    QSqlQuery query;
    query.prepare(QStringLiteral("UPDATE EMPLOYES SET FACE_TEMPLATE=?, FACE_REFERENCE=? "
                                 "WHERE ID_EMPLOYE=%1").arg(id));
    query.addBindValue(gabarit);
    query.addBindValue(image);
    return query.exec() && query.numRowsAffected() == 1;
}

qlonglong identifier(const Visage &visage, const QList<Reference> &base)
{
    double premier = -1.0;
    double second = -1.0;
    qlonglong id = 0;
    for (const auto &reference : base) {
        double score = 0.0;
        for (size_t i = 0; i < visage.size(); ++i)
            score += visage[i] * reference.visage[i];
        if (score > premier) {
            second = premier;
            premier = score;
            id = reference.id;
        } else if (score > second) {
            second = score;
        }
    }
    return premier >= similariteMinimale && premier - second >= 0.06 ? id : 0;
}

class CameraDialog : public QDialog
{
public:
    CameraDialog(QWidget *parent, QList<Reference> base, qlonglong inscrit)
        : QDialog(parent), m_base(std::move(base)), m_inscrit(inscrit)
    {
        setWindowTitle(m_inscrit ? tr("Enregistrer mon visage") : tr("Connexion par visage"));
        auto *layout = new QVBoxLayout(this);
        auto *choixCamera = new QComboBox(this);
        choixCamera->setAccessibleName(tr("Caméra"));
        const auto cameras = QMediaDevices::videoInputs();
        const auto estVirtuelle = [](const QCameraDevice &camera) {
            const auto nom = camera.description().toCaseFolded();
            return nom.contains("virtual") || nom.contains("virtuelle") || nom.contains("obs")
                || nom.contains("droidcam") || nom.contains("manycam") || nom.contains("snap camera");
        };
        int selection = -1;
        for (int i = 0; i < cameras.size(); ++i) {
            choixCamera->addItem(cameras[i].description());
            if (!estVirtuelle(cameras[i]) && (selection < 0 || cameras[i].isDefault()))
                selection = i;
        }
        if (!cameras.isEmpty()) {
            choixCamera->setCurrentIndex(qMax(0, selection));
            m_camera.setCameraDevice(cameras.at(choixCamera->currentIndex()));
            layout->addWidget(choixCamera);
        }
        connect(choixCamera, &QComboBox::currentIndexChanged, this, [this, cameras](int index) {
            if (index < 0 || index >= cameras.size())
                return;
            m_camera.stop();
            m_ignorerImage = m_attente;
            m_candidat = 0;
            m_image.clear();
            m_frame = {};
            afficher({}, QColor("#dc3535"));
            m_camera.setCameraDevice(cameras.at(index));
            m_camera.start();
        });
        m_apercu = new QLabel(this);
        m_apercu->setFixedSize(560, 420);
        m_apercu->setAlignment(Qt::AlignCenter);
        layout->addWidget(m_apercu);
        m_statut = new QLabel(tr("Ouverture de la caméra…"), this);
        m_statut->setWordWrap(true);
        layout->addWidget(m_statut);
        afficher({}, QColor("#dc3535"));
        if (m_inscrit) {
            auto *capturer = new QPushButton(tr("Capturer et enregistrer l’image témoin"), this);
            layout->addWidget(capturer);
            connect(capturer, &QPushButton::clicked, this, [this] {
                if (m_image.isEmpty() || !m_captureAge.isValid() || m_captureAge.elapsed() > 1200) {
                    m_statut->setText(tr("Placez un seul visage de face dans le cercle."));
                    return;
                }
                if (!enregistrer(m_inscrit, m_gabarit, m_image)) {
                    m_statut->setText(tr("Oracle a refusé l’enregistrement de l’image témoin."));
                    return;
                }
                accept();
            });
        }
        auto *annuler = new QPushButton(tr("Fermer"), this);
        layout->addWidget(annuler);
        connect(annuler, &QPushButton::clicked, this, &QDialog::reject);

        m_session.setCamera(&m_camera);
        m_session.setVideoSink(&m_video);
        connect(&m_camera, &QCamera::errorOccurred, this,
                [this](QCamera::Error, const QString &erreur) { m_statut->setText(erreur); });
        connect(&m_video, &QVideoSink::videoFrameChanged, this, [this](const QVideoFrame &frame) {
            if (m_attente || (m_intervalle.isValid() && m_intervalle.elapsed() < 180))
                return;
            m_frame = frame.toImage().scaled(640, 480, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            if (m_frame.isNull())
                return;
            m_intervalle.start();
            if (!m_ready) {
                afficher({}, QColor("#dc3535"));
                return;
            }
            QBuffer buffer;
            buffer.open(QIODevice::WriteOnly);
            if (!m_frame.save(&buffer, "JPEG", 82))
                return;
            m_attente = true;
            m_worker.write(buffer.data().toBase64() + '\n');
        });
        connect(&m_worker, &QProcess::readyReadStandardOutput, this, [this] {
            while (m_worker.canReadLine())
                traiter(QJsonDocument::fromJson(m_worker.readLine()).object());
        });
        connect(&m_worker, &QProcess::errorOccurred, this,
                [this](QProcess::ProcessError) { moteurIndisponible(); });
        connect(&m_worker, &QProcess::finished, this,
                [this](int, QProcess::ExitStatus) { moteurIndisponible(); });
        QTimer::singleShot(45000, this, [this] {
            if (!m_ready)
                moteurIndisponible();
        });
        auto *surveillance = new QTimer(this);
        connect(surveillance, &QTimer::timeout, this, [this] {
            if (m_ready && m_attente && m_intervalle.elapsed() > 15000)
                moteurIndisponible();
        });
        surveillance->start(1000);
    }

    bool demarrer()
    {
        if (m_camera.cameraDevice().isNull()) {
            m_statut->setText(tr("Aucune caméra détectée. Vérifiez sa connexion et les autorisations Windows."));
            return false;
        }
        m_camera.start();
        const QDir dossier(qEnvironmentVariable("FASHIONOVA_FACE_DIR",
            QCoreApplication::applicationDirPath() + "/face"));
        QString python = qEnvironmentVariable("FASHIONOVA_FACE_PYTHON");
        if (python.isEmpty() && dossier.exists("python/python.exe"))
            python = dossier.filePath("python/python.exe");
        if (python.isEmpty())
            python = QStandardPaths::findExecutable(QStringLiteral("python"));
        if (python.isEmpty() || !dossier.exists("yunet.onnx") || !dossier.exists("sface.onnx")) {
            moteurIndisponible();
            return false;
        }
        QFile script(QStringLiteral(":/employes/face_worker.py"));
        if (!script.open(QIODevice::ReadOnly)) {
            moteurIndisponible();
            return false;
        }
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("PYTHONPATH"), dossier.filePath("packages"));
        m_worker.setProcessEnvironment(env);
        m_worker.start(python, {QStringLiteral("-B"), QStringLiteral("-u"), QStringLiteral("-c"),
                                QString::fromUtf8(script.readAll()), dossier.absolutePath(),
                                m_inscrit ? QStringLiteral("enroll") : QStringLiteral("login")});
        return true;
    }

    ~CameraDialog() override
    {
        m_camera.stop();
        if (m_worker.state() != QProcess::NotRunning) {
            m_worker.disconnect(this);
            m_worker.kill();
            m_worker.waitForFinished(1000);
        }
    }

    qlonglong employeId() const { return m_id; }

private:
    void moteurIndisponible()
    {
        m_ready = false;
        m_attente = false;
        m_statut->setText(tr("Aperçu caméra. Pour activer la reconnaissance, configurez Python, OpenCV et les modèles Face ID."));
    }

    void afficher(const QJsonArray &box, const QColor &couleur)
    {
        QPixmap apercu(m_apercu->size());
        apercu.fill(QColor("#151d2c"));
        QPainter peintre(&apercu);
        peintre.setRenderHint(QPainter::Antialiasing);
        const QSize taille = m_frame.isNull() ? QSize() : m_frame.size().scaled(apercu.size(), Qt::KeepAspectRatio);
        const QRect zone((apercu.width() - taille.width()) / 2, (apercu.height() - taille.height()) / 2,
                         taille.width(), taille.height());
        if (!m_frame.isNull())
            peintre.drawImage(zone, m_frame);
        QPointF centre = apercu.rect().center();
        double rayon = 115;
        if (box.size() == 4 && !zone.isEmpty()) {
            centre = QPointF(zone.x() + (box[0].toDouble() + box[2].toDouble() / 2) * zone.width(),
                             zone.y() + (box[1].toDouble() + box[3].toDouble() / 2) * zone.height());
            rayon = qMax(box[2].toDouble() * zone.width(), box[3].toDouble() * zone.height()) * 0.62;
        }
        peintre.setPen(QPen(couleur, 5));
        peintre.drawEllipse(centre, rayon, rayon);
        peintre.end();
        m_apercu->setPixmap(apercu);
    }

    void traiter(const QJsonObject &resultat)
    {
        const QString etat = resultat.value("state").toString();
        if (etat == QStringLiteral("ready")) {
            m_ready = true;
            afficher({}, QColor("#dc3535"));
            m_statut->setText(tr("Regardez la caméra, un seul visage à la fois."));
            return;
        }
        m_attente = false;
        if (m_ignorerImage) {
            m_ignorerImage = false;
            return;
        }
        Visage visage{};
        const auto gabarit = resultat.value("descriptor").toString();
        if (etat != QStringLiteral("face") || !decoder(gabarit, visage)) {
            m_image.clear();
            m_candidat = 0;
            afficher({}, QColor("#dc3535"));
            m_statut->setText(etat == QStringLiteral("nearer")
                ? tr("Rapprochez votre visage de la caméra.")
                : tr("Placez un seul visage dans le cercle."));
            return;
        }
        const auto box = resultat.value("box").toArray();
        const auto rotation = resultat.value("turn").toDouble();
        afficher(box, QColor("#f19028"));
        if (m_inscrit) {
            m_image = std::abs(rotation) <= 0.18 ? resultat.value("reference").toString() : QString();
            m_gabarit = gabarit;
            m_captureAge.start();
            m_statut->setText(!m_image.isEmpty() ? tr("Visage prêt. Cliquez sur Capturer.")
                                                  : tr("Regardez droit devant vous."));
            return;
        }
        const auto id = identifier(visage, m_base);
        if (!id) {
            afficher(box, QColor("#dc3535"));
            m_statut->setText(tr("Visage détecté. Regardez la caméra de face, avec la lumière devant vous."));
            return;
        }
        if (id != m_candidat || !m_captureAge.isValid() || m_captureAge.elapsed() > 12000) {
            m_candidat = 0;
            if (std::abs(rotation) > 0.18) {
                m_statut->setText(tr("Regardez droit devant vous."));
                return;
            }
            m_candidat = id;
            m_depart = rotation;
            m_sens = QRandomGenerator::global()->bounded(2) ? 1 : -1;
            m_mouvementObserve = false;
            m_captureAge.start();
        }
        if (!m_mouvementObserve) {
            m_mouvementObserve = m_sens * (rotation - m_depart) >= 0.14 && m_captureAge.elapsed() >= 650;
            if (!m_mouvementObserve) {
                m_statut->setText(m_sens > 0 ? tr("Tournez légèrement vers la droite de l’aperçu.")
                                            : tr("Tournez légèrement vers la gauche de l’aperçu."));
                return;
            }
        }
        if (std::abs(rotation - m_depart) > 0.08 || std::abs(rotation) > 0.18) {
            m_statut->setText(tr("Revenez de face pour terminer la connexion."));
            return;
        }
        m_id = id;
        afficher(box, QColor("#289d58"));
        m_statut->setText(tr("Visage reconnu."));
        m_camera.stop();
        QTimer::singleShot(450, this, &QDialog::accept);
    }

    QList<Reference> m_base;
    qlonglong m_inscrit = 0;
    qlonglong m_candidat = 0;
    qlonglong m_id = 0;
    int m_sens = 0;
    double m_depart = 0;
    bool m_ready = false;
    bool m_attente = false;
    bool m_ignorerImage = false;
    bool m_mouvementObserve = false;
    QLabel *m_apercu = nullptr;
    QLabel *m_statut = nullptr;
    QImage m_frame;
    QString m_image;
    QString m_gabarit;
    QElapsedTimer m_intervalle;
    QElapsedTimer m_captureAge;
    QProcess m_worker;
    QCamera m_camera;
    QVideoSink m_video;
    QMediaCaptureSession m_session;
};

}

bool ouvrirConnexionVisage(QWidget *parent, Employe *employe, const Employe *inscription)
{
    QList<Reference> base;
    if (!references(base)) {
        QMessageBox::warning(parent, QObject::tr("Face ID"),
                             QObject::tr("Exécutez la migration Face ID dans le schéma Oracle."));
        return false;
    }
    if (!inscription && base.isEmpty()) {
        QMessageBox::information(parent, QObject::tr("Face ID"),
                                 QObject::tr("Aucun visage enregistré. Utilisez « Enregistrer mon visage » avec votre mot de passe."));
        return false;
    }
    CameraDialog dialogue(parent, base, inscription ? inscription->id : 0);
    dialogue.demarrer();
    if (dialogue.exec() != QDialog::Accepted)
        return false;
    if (inscription)
        return true;
    for (const auto &candidat : Employe::afficher()) {
        if (candidat.id == dialogue.employeId()) {
            *employe = candidat;
            return true;
        }
    }
    QMessageBox::warning(parent, QObject::tr("Face ID"), QObject::tr("Compte employé introuvable."));
    return false;
}
