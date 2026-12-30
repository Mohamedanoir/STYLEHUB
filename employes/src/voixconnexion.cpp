#include "voixconnexion.h"
#include "employe.h"

#include <QAudioSource>
#include <QAudioDevice>
#include <QBuffer>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMediaDevices>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>
#include <QtEndian>
#include <cmath>
#include <cstring>

namespace {
constexpr int dureeCapture = 8500;

QString phraseAleatoire()
{
    const QStringList mots{"bleu", "rouge", "orange", "vert", "jaune", "blanc", "noir", "rose"};
    QStringList phrase{"je confirme ma connexion"};
    while (phrase.size() < 6)
        phrase.append(mots.at(QRandomGenerator::global()->bounded(int(mots.size()))));
    return phrase.join(' ');
}

double similarite(const QString &reference, const QString &essai)
{
    const auto premier = QByteArray::fromBase64(reference.toLatin1());
    const auto second = QByteArray::fromBase64(essai.toLatin1());
    if (premier.size() != 512 || second.size() != 512)
        return -1.0;
    double produit = 0;
    for (int i = 0; i < 512; i += 4) {
        const auto a = qFromLittleEndian<quint32>(premier.constData() + i);
        const auto b = qFromLittleEndian<quint32>(second.constData() + i);
        float x, y;
        std::memcpy(&x, &a, sizeof x);
        std::memcpy(&y, &b, sizeof y);
        if (!std::isfinite(x) || !std::isfinite(y))
            return -1.0;
        produit += x * y;
    }
    return produit;
}

bool enregistrer(qlonglong id, const QString &gabarit, const QString &audio)
{
    if (similarite(gabarit, gabarit) < 0.98 || audio.isEmpty() || audio.size() > 450000)
        return false;
    auto db = QSqlDatabase::database();
    if (!db.transaction())
        return false;
    QSqlQuery query(db);
    query.prepare(QStringLiteral("UPDATE EMPLOYES SET VOICE_TEMPLATE=?, VOICE_REFERENCE=EMPTY_CLOB() "
                                 "WHERE ID_EMPLOYE=%1").arg(id));
    query.addBindValue(gabarit);
    bool ok = query.exec() && query.numRowsAffected() == 1;
    if (ok) {
        query.prepare(QStringLiteral("BEGIN FOR e IN (SELECT VOICE_REFERENCE AS AUDIO "
                                     "FROM EMPLOYES WHERE ID_EMPLOYE=%1 FOR UPDATE) LOOP "
                                     "DBMS_LOB.WRITEAPPEND(e.AUDIO, ?, ?); END LOOP; END;").arg(id));
        for (qsizetype position = 0; ok && position < audio.size(); position += 3500) {
            const auto morceau = audio.mid(position, 3500);
            query.bindValue(0, int(morceau.size()));
            query.bindValue(1, morceau);
            ok = query.exec();
        }
    }
    query.finish();
    if (ok && db.commit())
        return true;
    db.rollback();
    return false;
}
}

bool verifierVoix(QWidget *parent, const Employe &employe, bool inscription)
{
    QSqlQuery lecture;
    if (!lecture.exec(QStringLiteral("SELECT VOICE_TEMPLATE FROM EMPLOYES WHERE ID_EMPLOYE=%1").arg(employe.id))
        || !lecture.next()) {
        QMessageBox::warning(parent, QObject::tr("Connexion vocale"),
                             QObject::tr("La migration Oracle pour la connexion vocale est requise."));
        return false;
    }
    const QString reference = lecture.value(0).toString();
    lecture.finish();
    if (!inscription && reference.isEmpty()) {
        QMessageBox::information(parent, QObject::tr("Connexion vocale"),
                                 QObject::tr("Connectez-vous d’abord avec votre mot de passe pour enregistrer votre voix."));
        return false;
    }
    const auto micro = QMediaDevices::defaultAudioInput();
    const QDir dossier(QCoreApplication::applicationDirPath() + "/voice");
    const auto pythonConfigure = qEnvironmentVariable("FASHIONOVA_VOICE_PYTHON");
    const QString pythonPortable = dossier.absoluteFilePath("../face/python/python.exe");
    const auto python = !pythonConfigure.isEmpty() ? pythonConfigure
        : QFile::exists(pythonPortable) ? pythonPortable : QStandardPaths::findExecutable("python");
    QFile script(QStringLiteral(":/employes/voice_worker.py"));
    if (micro.isNull() || python.isEmpty() || !dossier.exists("vosk-model-small-fr-0.22")
        || !dossier.exists("vosk-model-spk-0.4") || !script.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(parent, QObject::tr("Connexion vocale"),
                             QObject::tr("Vérifiez le microphone et les modèles vocaux installés."));
        return false;
    }
    QAudioFormat format;
    format.setSampleRate(16000);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    if (!micro.isFormatSupported(format))
        format = micro.preferredFormat();
    if (!format.isValid() || format.channelCount() > 2)
        return false;
    QString type = QStringLiteral("int16");
    if (format.sampleFormat() == QAudioFormat::Float) type = QStringLiteral("float");
    if (format.sampleFormat() == QAudioFormat::Int32) type = QStringLiteral("int32");
    if (format.sampleFormat() == QAudioFormat::UInt8) type = QStringLiteral("uint8");

    QDialog dialogue(parent);
    dialogue.setWindowTitle(inscription ? QObject::tr("Enregistrer ma voix") : QObject::tr("Connexion par voix"));
    auto *layout = new QVBoxLayout(&dialogue);
    const auto phrase = phraseAleatoire();
    auto *texte = new QLabel(QObject::tr("Cliquez sur Enregistrer, puis lisez cette phrase :\n%1").arg(phrase));
    texte->setWordWrap(true);
    layout->addWidget(texte);
    auto *statut = new QLabel;
    statut->setWordWrap(true);
    layout->addWidget(statut);
    auto *bouton = new QPushButton(QObject::tr("Enregistrer"));
    auto *annuler = new QPushButton(QObject::tr("Fermer"));
    layout->addWidget(bouton);
    layout->addWidget(annuler);
    QObject::connect(annuler, &QPushButton::clicked, &dialogue, &QDialog::reject);

    QBuffer buffer;
    QAudioSource source(micro, format);
    QProcess moteur;
    const auto echec = [&] {
        statut->setText(QObject::tr("Vérification indisponible. Fermez cette fenêtre et réessayez."));
    };
    QObject::connect(&moteur, &QProcess::errorOccurred, &dialogue, echec);
    QObject::connect(&moteur, &QProcess::started, &dialogue, [&] {
        moteur.write(buffer.data().toBase64());
        moteur.closeWriteChannel();
    });
    QObject::connect(&moteur, &QProcess::finished, &dialogue, [&](int code, QProcess::ExitStatus sortie) {
        if (code != 0 || sortie != QProcess::NormalExit) {
            echec();
            return;
        }
        const auto resultat = QJsonDocument::fromJson(moteur.readAllStandardOutput()).object();
        const auto gabarit = resultat.value("template").toString();
        if (resultat.value("text").toString().simplified() != phrase || gabarit.isEmpty()) {
            statut->setText(QObject::tr("Phrase ou voix non reconnue. Fermez la fenêtre et réessayez."));
            return;
        }
        const bool accepte = inscription ? enregistrer(employe.id, gabarit, resultat.value("wav").toString())
                                         : similarite(reference, gabarit) >= 0.75;
        if (accepte)
            dialogue.accept();
        else
            statut->setText(inscription ? QObject::tr("Oracle a refusé l’enregistrement.")
                                        : QObject::tr("Voix non reconnue pour ce compte."));
    });
    QObject::connect(bouton, &QPushButton::clicked, &dialogue, [&] {
        bouton->setEnabled(false);
        buffer.open(QIODevice::WriteOnly);
        source.start(&buffer);
        statut->setText(QObject::tr("Enregistrement en cours…"));
        QTimer::singleShot(dureeCapture, &dialogue, [&] {
            source.stop();
            buffer.close();
            if (buffer.data().isEmpty()) {
                echec();
                return;
            }
            statut->setText(QObject::tr("Vérification de la phrase et de la voix…"));
            moteur.start(python, {"-B", "-c", QString::fromUtf8(script.readAll()), dossier.absolutePath(),
                                  QString::number(format.sampleRate()), QString::number(format.channelCount()), type});
        });
    });
    const bool accepte = dialogue.exec() == QDialog::Accepted;
    source.stop();
    if (moteur.state() != QProcess::NotRunning) {
        moteur.kill();
        moteur.waitForFinished(1000);
    }
    return accepte;
}
