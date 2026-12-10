#include "gpubench.h"
#include "common.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <thread>

namespace GpuBench {

QList<SceneResult> run(const QList<int> &adapters, int scene, int seconds, std::atomic_bool &cancel)
{
    QList<SceneResult> results;
    QTemporaryDir dir;
    QList<QProcess *> procs;
    QStringList outs;
    for (int i = 0; i < adapters.size(); ++i) {
        const QString out = dir.filePath(QString("gpu%1.json").arg(i));
        outs << out;
        auto *p = new QProcess;
        p->setProcessChannelMode(QProcess::MergedChannels);
        p->start(QCoreApplication::applicationFilePath(),
                 { "--gpu-scene", QString::number(scene), "--seconds", QString::number(seconds),
                   "--adapter", QString::number(adapters[i]), "--out", out });
        procs << p;
    }
    QElapsedTimer t;
    t.start();
    const qint64 limit = qint64(seconds) * 1000 + 60000;
    bool allDone = false;
    while (!allDone) {
        allDone = true;
        for (QProcess *p : procs) {
            if (p->state() != QProcess::NotRunning) {
                p->waitForFinished(200);
                if (p->state() != QProcess::NotRunning)
                    allDone = false;
            }
        }
        if (cancel.load() || t.elapsed() > limit) {
            for (QProcess *p : procs)
                if (p->state() != QProcess::NotRunning)
                    p->kill();
            for (QProcess *p : procs)
                p->waitForFinished(3000);
            break;
        }
    }
    for (int i = 0; i < procs.size(); ++i) {
        SceneResult r;
        QProcess *p = procs[i];
        QFile f(outs[i]);
        if (cancel.load()) {
            r.error = "abgebrochen";
        } else if (p->exitStatus() != QProcess::NormalExit || p->exitCode() != 0
                   || !f.open(QIODevice::ReadOnly)) {
            r.error = "Der 3D-Test ist abgestürzt oder konnte nicht starten (Grafiktreiber?)";
        } else {
            const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
            r.avgFps = o["avgFps"].toDouble();
            r.minFps = o["minFps"].toDouble();
            r.maxFps = o["maxFps"].toDouble();
            r.seconds = o["seconds"].toDouble();
            r.ok = r.avgFps > 0;
            if (!r.ok)
                r.error = "Keine Bilder gerendert";
        }
        results << r;
        delete p;
    }
    return results;
}

} // namespace GpuBench
