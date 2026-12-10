#include "benchmarkcontroller.h"
#include "aianalyzer.h"
#include "common.h"
#include "cpubench.h"
#include "database.h"
#include "driverupdater.h"
#include "eventlogreader.h"
#include "gpubench.h"
#include "hardwareinfo.h"
#include "sensormonitor.h"
#include "toolrunner.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QSettings>
#include <QThread>
#include <algorithm>

namespace {
QString tempStatus(double c, double warn, double bad)
{
    return c >= bad ? "fehler" : (c >= warn ? "warnung" : "ok");
}
QString num(double v, int d = 0)
{
    return QString::number(v, 'f', d);
}
QString systemDrive()
{
#ifdef Q_OS_WIN
    return qEnvironmentVariable("SystemDrive", "C:") + "\\";
#else
    return "/tmp/";
#endif
}
} // namespace

BenchmarkController::BenchmarkController(Database *db, HardwareInfo *hw, SensorMonitor *sensors,
                                         AiAnalyzer *ai, QObject *parent)
    : QObject(parent), m_db(db), m_hw(hw), m_sensors(sensors), m_ai(ai)
{
    m_status = "Bereit";
    connect(m_sensors, &SensorMonitor::sample, this, [this](const QString &n, double v) {
        if (m_running && m_runId > 0 && v > 0)
            m_db->addSample(m_runId, n, v);
    });
}

BenchmarkController::~BenchmarkController()
{
    m_cancel = true;
    if (m_thread) {
        m_thread->join();
        delete m_thread;
    }
}

void BenchmarkController::start(const QString &mode, int minutes)
{
    if (m_running)
        return;
    if (m_thread) {
        m_thread->join();
        delete m_thread;
        m_thread = nullptr;
    }
    m_steps.clear();
    m_adapters.clear();
    m_gpuNames.clear();
    for (const QVariant &g : m_hw->gpus()) {
        m_adapters << g.toMap()["index"].toInt();
        m_gpuNames << g.toMap()["name"].toString();
    }
    buildPlan(mode, std::max(1, minutes));
    if (m_steps.empty())
        return;

    m_totalWeight = 0;
    m_rows.clear();
    for (const Step &s : m_steps) {
        m_totalWeight += s.weight;
        QVariantMap r;
        r["group"] = s.group;
        r["device"] = s.device;
        r["name"] = s.name;
        r["tool"] = s.tool;
        r["state"] = "wartet";
        r["result"] = "";
        r["status"] = "";
        r["pct"] = 0.0;
        m_rows << r;
    }
    m_doneWeight = 0;
    m_progress = 0;
    m_mode = mode;
    m_cancel = false;
    m_running = true;
    m_startedAt = QDateTime::currentDateTime();
    m_pendingEvents.clear();
    m_sensors->resetMax();
    m_runId = m_db->beginRun(mode, m_hw->toJson());
    m_status = "Starte …";
    emit runningChanged();
    emit rowsChanged();
    emit progressChanged();
    m_thread = new std::thread([this] { work(); });
}

void BenchmarkController::stop()
{
    if (m_running) {
        m_cancel = true;
        m_status = "Wird abgebrochen …";
        emit progressChanged();
    }
}

void BenchmarkController::buildPlan(const QString &mode, int minutes)
{
    addDrivers();   // zuerst: Treiber prüfen und bei Bedarf aktualisieren
    if (mode == "cpu" || mode == "alles")
        addCpu();
    if (mode == "gpu" || mode == "alles")
        addGpu();
    if (mode == "speicher" || mode == "alles") {
        addMemory();
        addDisk();
    }
    if (mode == "stabil" || mode == "alles") {
        addStability(mode == "alles" ? std::min(minutes, 15) : minutes);
        addEvents();
    }
}

void BenchmarkController::addCpu()
{
    const int threads = std::max(1, QThread::idealThreadCount());
    m_steps.push_back({ "CPU", "CPU", "Einzelkern-Rechenleistung", "Eigener Rechentest", 5,
        [](std::atomic_bool &c, const Prog &) {
            Outcome o;
            o.value = CpuBench::singleCore(c, 5000);
            o.unit = "Punkte";
            o.display = num(o.value) + " Punkte";
            return o;
        } });
    m_steps.push_back({ "CPU", "CPU", "Alle Kerne (Multi-Thread)", "Eigener Rechentest, alle Threads", 9,
        [this, threads](std::atomic_bool &c, const Prog &) {
            Outcome o;
            m_sensors->resetMax();
            o.value = CpuBench::multiCore(c, 8000, threads);
            o.unit = "Punkte";
            o.display = num(o.value) + " Punkte";
            o.detail = QString("%1 Threads").arg(threads);
            const double t = m_sensors->snapshot().maxCpuTemp;
            if (t > 0)
                o.extras << Extra{ "CPU", "Höchste Temperatur (Volllast)", "°C", tempStatus(t, 85, 95),
                                   t >= 95 ? "Drosselgrenze erreicht" : QString(), t };
            return o;
        } });
    m_steps.push_back({ "CPU", "CPU", "Kompression", "7-Zip-Benchmark", 60,
        [](std::atomic_bool &c, const Prog &) {
            Outcome o;
            const auto r = ToolRunner::sevenZipBenchmark(c);
            if (!r.ok) {
                o.status = "warnung";
                o.detail = r.error;
                o.display = "nicht möglich";
                return o;
            }
            o.value = r.value;
            o.unit = "MIPS";
            o.detail = r.detail;
            o.display = num(o.value) + " MIPS";
            return o;
        } });
}

void BenchmarkController::addGpu()
{
    if (m_adapters.isEmpty()) {
        m_steps.push_back({ "GPU", "GPU", "Grafikkarte erkennen", "Systemabfrage", 1,
            [](std::atomic_bool &, const Prog &) {
                Outcome o;
                o.status = "fehler";
                o.display = "keine gefunden";
                o.detail = "Es wurde keine Grafikkarte erkannt.";
                return o;
            } });
        return;
    }
    const QList<int> adapters = m_adapters;
    const QStringList names = m_gpuNames;
    for (int g = 0; g < adapters.size(); ++g) {
        const int adapter = adapters[g];
        const QString dev = QString("GPU %1").arg(g + 1);
        const QString name = names.value(g);
        struct S { int scene; int secs; const char *title; };
        const S scenes[] = { { 1, 20, "3D-Szene „Landschaft“" }, { 2, 20, "3D-Szene „Kugelfeld“" },
                             { 3, 60, "Dauerlast (60 Sekunden)" } };
        for (const S &s : scenes) {
            const int scene = s.scene, secs = s.secs;
            m_steps.push_back({ "GPU", dev, QString("%1 · %2").arg(dev, s.title), "Eigener 3D-Test · " + name,
                double(secs + 4),
                [this, adapter, scene, secs, name](std::atomic_bool &c, const Prog &) {
                    Outcome o;
                    m_sensors->resetMax();
                    const auto r = GpuBench::run({ adapter }, scene, secs, c).value(0);
                    if (!r.ok) {
                        o.status = c.load() ? "warnung" : "fehler";
                        o.display = c.load() ? "abgebrochen" : "Fehler";
                        o.detail = r.error;
                        return o;
                    }
                    o.value = r.avgFps;
                    o.unit = "FPS";
                    o.display = num(r.avgFps, 1) + " FPS";
                    o.detail = QString("%1 · niedrigste %2 / höchste %3 FPS").arg(name, num(r.minFps, 1), num(r.maxFps, 1));
                    if (r.avgFps < 5) {
                        o.status = "warnung";
                        o.detail += " · Sehr niedrige Bildrate: läuft die Grafikkarte im Software-Modus? Treiber prüfen.";
                    }
                    if (scene == 3) {
                        const auto snap = m_sensors->snapshot();
                        double t = 0;
                        for (double v : snap.maxGpuTemp)
                            t = std::max(t, v);
                        if (t > 0)
                            o.extras << Extra{ "GPU", "Höchste Temperatur (Dauerlast)", "°C", tempStatus(t, 85, 92),
                                               t >= 92 ? "Sehr heiß, Kühlung prüfen" : QString(), t };
                    }
                    return o;
                } });
        }
    }
    for (int g = 0; g < adapters.size(); ++g) {
        const int adapter = adapters[g];
        const QString dev = QString("GPU %1").arg(g + 1);
        m_steps.push_back({ "GPU", dev, dev + " · FurMark 2 (30 Sekunden)", "FurMark 2 (kostenlos für Privatnutzung)", 40,
            [this, adapter](std::atomic_bool &c, const Prog &) {
                Outcome o;
                m_sensors->resetMax();
                const auto r = ToolRunner::furmarkBenchmark(adapter, 30, c);
                o.detail = r.detail;
                if (!r.ok) {
                    o.status = "warnung";
                    o.display = c.load() ? "abgebrochen" : "nicht möglich";
                    o.detail = (r.detail.isEmpty() ? QString() : r.detail + " · ") + r.error;
                    return o;
                }
                o.value = r.value;
                o.unit = "FPS";
                o.display = num(r.value, 1) + " FPS";
                if (r.value < 5) {
                    o.status = "warnung";
                    o.detail += " · Sehr niedrige Bildrate: läuft die Grafikkarte im Software-Modus?";
                }
                const auto snap = m_sensors->snapshot();
                double t = 0;
                for (double v : snap.maxGpuTemp)
                    t = std::max(t, v);
                if (t > 0)
                    o.extras << Extra{ "GPU", "Höchste Temperatur (FurMark)", "°C", tempStatus(t, 85, 92),
                                       t >= 92 ? "Sehr heiß, Kühlung prüfen" : QString(), t };
                return o;
            } });
    }
    if (adapters.size() >= 2) {
        m_steps.push_back({ "GPU", "Alle GPUs", "Alle Grafikkarten gleichzeitig (60 Sekunden)",
                            "Eigener 3D-Test · prüft Netzteil und Kühlung", 64,
            [this, adapters](std::atomic_bool &c, const Prog &) {
                Outcome o;
                m_sensors->resetMax();
                const auto res = GpuBench::run(adapters, 3, 60, c);
                QStringList parts;
                int failed = 0;
                for (int i = 0; i < res.size(); ++i) {
                    if (!res[i].ok) {
                        ++failed;
                        parts << QString("GPU %1: %2").arg(i + 1).arg(res[i].error);
                    } else {
                        parts << QString("GPU %1: %2 FPS").arg(i + 1).arg(num(res[i].avgFps, 1));
                        o.extras << Extra{ QString("GPU %1").arg(i + 1), "Gemeinsame Dauerlast", "FPS", "ok",
                                           QString("niedrigste %1 FPS").arg(num(res[i].minFps, 1)), res[i].avgFps };
                    }
                }
                o.value = failed;
                o.unit = "Fehler";
                o.status = failed ? (c.load() ? "warnung" : "fehler") : "ok";
                o.display = failed ? QString("%1 Fehler").arg(failed) : "bestanden";
                o.detail = parts.join(" · ");
                return o;
            } });
    }
}

void BenchmarkController::addMemory()
{
    m_steps.push_back({ "Speicher", "Arbeitsspeicher", "Durchsatz", "Eigener Speichertest", 5,
        [](std::atomic_bool &c, const Prog &) {
            Outcome o;
            o.value = CpuBench::memoryBandwidth(c);
            o.unit = "GB/s";
            o.display = num(o.value, 1) + " GB/s";
            return o;
        } });
    m_steps.push_back({ "Speicher", "Arbeitsspeicher", "Fehlertest mit Mustern", "Eigener Speichertest", 25,
        [](std::atomic_bool &c, const Prog &p) {
            Outcome o;
            const quint64 errors = CpuBench::memoryPatternTest(c, 1024ull << 20, 2, p);
            o.value = double(errors);
            o.unit = "Fehler";
            o.status = errors ? "fehler" : "ok";
            o.display = errors ? QString("%1 Fehler").arg(errors) : "keine Fehler";
            if (errors)
                o.detail = "Der Arbeitsspeicher liefert falsche Daten. Takt/XMP zurücksetzen und Riegel einzeln prüfen.";
            return o;
        } });
}

void BenchmarkController::addDisk()
{
    m_steps.push_back({ "Speicher", "Laufwerk", "Lesen und Schreiben (Systemlaufwerk)", "DiskSpd", 28,
        [](std::atomic_bool &c, const Prog &) {
            Outcome o;
            const auto r = ToolRunner::diskBenchmark(systemDrive(), 20, c);
            if (!r.ok) {
                o.status = "warnung";
                o.display = "nicht möglich";
                o.detail = r.error;
                return o;
            }
            o.value = r.value;
            o.unit = "MiB/s";
            o.display = num(r.value) + " MiB/s";
            o.detail = r.detail;
            return o;
        } });
}

void BenchmarkController::addStability(int minutes)
{
    const int threads = std::max(1, QThread::idealThreadCount());
    const QList<int> adapters = m_adapters;
    m_steps.push_back({ "Stabilität", "System",
                        QString("Dauertest %1 Min. (CPU, RAM, Laufwerk, alle GPUs)").arg(minutes),
                        "Alles gleichzeitig mit Fehlerprüfung", double(minutes * 60),
        [this, minutes, threads, adapters](std::atomic_bool &c, const Prog &p) {
            Outcome o;
            m_sensors->resetMax();
            const int ms = minutes * 60 * 1000, secs = minutes * 60;
            std::atomic<quint64> cpuErr{ 0 }, memErr{ 0 };
            std::atomic<int> doneThreads{ 0 };
            QList<GpuBench::SceneResult> gpuRes;
            double diskSum = 0;
            int diskN = 0;
            QString diskErr;
            const QString drive = systemDrive();

            std::thread tCpu([&] { cpuErr = CpuBench::stress(c, ms, threads, nullptr); ++doneThreads; });
            std::thread tMem([&] {
                QElapsedTimer t;
                t.start();
                while (t.elapsed() < ms && !c.load())
                    memErr += CpuBench::memoryPatternTest(c, 512ull << 20, 1, nullptr);
                ++doneThreads;
            });
            std::thread tGpu([&] {
                if (!adapters.isEmpty())
                    gpuRes = GpuBench::run(adapters, 3, secs, c);
                ++doneThreads;
            });
            std::thread tDisk([&] {
                QElapsedTimer t;
                t.start();
                while (t.elapsed() < ms - 25000 && !c.load()) {
                    const auto r = ToolRunner::diskBenchmark(drive, 20, c);
                    if (!r.ok) {
                        diskErr = r.error;
                        break;
                    }
                    diskSum += r.value;
                    ++diskN;
                }
                ++doneThreads;
            });
            QElapsedTimer t;
            t.start();
            while (doneThreads.load() < 4) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                p(std::min(1.0, double(t.elapsed()) / double(ms)));
            }
            tCpu.join();
            tMem.join();
            tGpu.join();
            tDisk.join();

            int gpuFail = 0;
            for (int i = 0; i < gpuRes.size(); ++i) {
                if (!gpuRes[i].ok) {
                    ++gpuFail;
                } else {
                    o.extras << Extra{ QString("GPU %1").arg(i + 1), "Dauertest (niedrigste Bildrate)", "FPS", gpuRes[i].avgFps < 5 ? "warnung" : "ok",
                                       QString("Durchschnitt %1 FPS").arg(num(gpuRes[i].avgFps, 1)), gpuRes[i].minFps };
                }
            }
            const quint64 errors = cpuErr.load() + memErr.load() + quint64(gpuFail);
            o.extras << Extra{ "CPU", "Rechenfehler im Dauertest", "Fehler", cpuErr.load() ? "fehler" : "ok",
                               cpuErr.load() ? "Die CPU hat falsche Ergebnisse berechnet" : QString(), double(cpuErr.load()) };
            o.extras << Extra{ "Arbeitsspeicher", "Speicherfehler im Dauertest", "Fehler", memErr.load() ? "fehler" : "ok",
                               memErr.load() ? "Der Arbeitsspeicher liefert falsche Daten" : QString(), double(memErr.load()) };
            if (diskN > 0)
                o.extras << Extra{ "Laufwerk", "Durchsatz im Dauertest", "MiB/s", "ok", QString(), diskSum / diskN };
            const auto snap = m_sensors->snapshot();
            if (snap.maxCpuTemp > 0)
                o.extras << Extra{ "CPU", "Höchste Temperatur (Dauertest)", "°C", tempStatus(snap.maxCpuTemp, 85, 95),
                                   snap.maxCpuTemp >= 95 ? "Drosselgrenze erreicht" : QString(), snap.maxCpuTemp };
            for (int i = 0; i < snap.maxGpuTemp.size(); ++i)
                if (snap.maxGpuTemp[i] > 0)
                    o.extras << Extra{ QString("GPU %1").arg(i + 1), "Höchste Temperatur (Dauertest)", "°C",
                                       tempStatus(snap.maxGpuTemp[i], 85, 92), QString(), snap.maxGpuTemp[i] };

            o.value = double(errors);
            o.unit = "Fehler";
            QStringList det;
            if (gpuFail)
                det << QString("%1 Grafikkarte(n) sind im Test ausgefallen (Treiber-Absturz oder Abbruch)").arg(gpuFail);
            if (!diskErr.isEmpty())
                det << "Laufwerkstest: " + diskErr;
            o.detail = det.join(" · ");
            if (c.load()) {
                o.status = "warnung";
                o.display = "abgebrochen";
            } else if (errors) {
                o.status = "fehler";
                o.display = QString("%1 Fehler").arg(errors);
            } else {
                o.display = "bestanden";
                if (!diskErr.isEmpty())
                    o.status = "warnung";
            }
            return o;
        } });
}

void BenchmarkController::addDrivers()
{
    const bool autoInstall = QSettings().value("drivers/auto", true).toBool();
    m_steps.push_back({ "System", "Treiber", autoInstall ? "Treiber prüfen und aktualisieren" : "Treiber prüfen",
                        "Windows Update (Treiber)", autoInstall ? 30.0 : 10.0,
        [autoInstall](std::atomic_bool &c, const Prog &) {
            Outcome o;
            DriverUpdater::Result r = DriverUpdater::run(false, c);
            if (!r.ok) {
                o.status = "warnung";
                o.display = c.load() ? "abgebrochen" : "nicht möglich";
                o.detail = r.error + " · Der Test läuft trotzdem weiter.";
                return o;
            }
            if (r.pending == 0) {
                o.display = "Alle Treiber aktuell";
                return o;
            }
            if (autoInstall && !c.load()) {
                r = DriverUpdater::run(true, c);
                if (!r.ok) {
                    o.status = "warnung";
                    o.display = "Update fehlgeschlagen";
                    o.detail = r.error;
                    return o;
                }
                o.value = r.installed;
                o.unit = "Treiber";
                o.display = QString("%1 von %2 aktualisiert").arg(r.installed).arg(r.pending);
                o.detail = r.detail;
                if (r.failed)
                    o.status = "warnung";
                if (r.rebootRequired) {
                    o.status = "warnung";
                    o.detail += "\nNeustart nötig: Die neuen Treiber sind erst danach aktiv. Die Messungen laufen noch mit den alten Treibern.";
                }
                return o;
            }
            o.value = r.pending;
            o.unit = "Treiber";
            o.status = "warnung";
            o.display = QString("%1 Treiber veraltet").arg(r.pending);
            o.detail = r.detail + "\nAutomatisches Aktualisieren ist in den Einstellungen ausgeschaltet.";
            return o;
        } });
}

void BenchmarkController::addEvents()
{
    m_steps.push_back({ "Stabilität", "Windows", "Neue Fehler in den Windows-Protokollen", "Ereignisanzeige + KI-Wissensbasis", 20,
        [this](std::atomic_bool &, const Prog &) {
            Outcome o;
            const QVariantList ev = EventLogReader::read(m_startedAt.addSecs(-5));
            QVariantList enriched;
            int crit = 0, err = 0, warn = 0;
            for (const QVariant &v : ev) {
                QVariantMap e = v.toMap();
                const QVariantMap x = m_ai->explain(e["provider"].toString(), e["id"].toInt(), e["level"].toString(),
                                                     e["message"].toString());
                for (auto it = x.begin(); it != x.end(); ++it)
                    e.insert(it.key(), it.value());
                enriched << e;
                const QString l = e["level"].toString();
                if (l == "Kritisch") ++crit; else if (l == "Fehler") ++err; else ++warn;
            }
            {
                QMutexLocker l(&m_evMutex);
                m_pendingEvents = enriched;
            }
            o.value = crit + err;
            o.unit = "Einträge";
            o.display = QString("%1 kritisch/Fehler, %2 Warnungen").arg(crit + err).arg(warn);
            o.status = crit ? "fehler" : (err || warn ? "warnung" : "ok");
            if (crit + err)
                o.detail = "Während des Tests hat Windows Fehler protokolliert – Details unter „Windows-Protokolle“ und im Verlauf.";
            return o;
        } });
}

void BenchmarkController::work()
{
    for (size_t i = 0; i < m_steps.size() && !m_cancel.load(); ++i) {
        QMetaObject::invokeMethod(this, [this, i] { onStepStarted(int(i)); }, Qt::QueuedConnection);
        Outcome o = m_steps[i].fn(m_cancel, [this, i](double p) {
            QMetaObject::invokeMethod(this, [this, i, p] { onStepProgress(int(i), p); }, Qt::QueuedConnection);
        });
        QMetaObject::invokeMethod(this, [this, i, o] { onStepFinished(int(i), o); }, Qt::QueuedConnection);
    }
    const bool cancelled = m_cancel.load();
    QMetaObject::invokeMethod(this, [this, cancelled] { onDone(cancelled); }, Qt::QueuedConnection);
}

void BenchmarkController::setRow(int i, const QString &state, const QString &result, const QString &status, double pct)
{
    if (i < 0 || i >= m_rows.size())
        return;
    QVariantMap r = m_rows[i].toMap();
    r["state"] = state;
    if (!result.isNull())
        r["result"] = result;
    if (!status.isNull())
        r["status"] = status;
    r["pct"] = pct;
    m_rows[i] = r;
    emit rowsChanged();
}

void BenchmarkController::onStepStarted(int i)
{
    m_status = "Läuft: " + m_steps[size_t(i)].name;
    setRow(i, "läuft", QString(), QString(), -1);
    emit progressChanged();
}

void BenchmarkController::onStepProgress(int i, double p)
{
    m_progress = std::min(1.0, (m_doneWeight + m_steps[size_t(i)].weight * p) / m_totalWeight);
    setRow(i, "läuft", QString(), QString(), p);
    emit progressChanged();
}

void BenchmarkController::onStepFinished(int i, const Outcome &o)
{
    const Step &s = m_steps[size_t(i)];
    m_doneWeight += s.weight;
    m_progress = std::min(1.0, m_doneWeight / m_totalWeight);
    setRow(i, "fertig", o.display, o.status, 1.0);
    emit progressChanged();
    m_db->addResult(m_runId, s.device, s.name, o.value, o.unit, o.status, o.detail);
    for (const Extra &e : o.extras)
        m_db->addResult(m_runId, e.device, e.test, e.value, e.unit, e.status, e.detail);
}

void BenchmarkController::onDone(bool cancelled)
{
    {
        QMutexLocker l(&m_evMutex);
        for (const QVariant &v : m_pendingEvents)
            m_db->addEvent(m_runId, v.toMap());
        m_pendingEvents.clear();
    }
    QString verdict, summary;
    if (cancelled) {
        verdict = "warnung";
        summary = "Der Test wurde abgebrochen. Bis dahin gemessene Werte sind gespeichert.";
    } else {
        summary = m_ai->summarize(m_runId, &verdict);
    }
    m_db->finishRun(m_runId, verdict, summary);
    m_lastRunId = m_runId;
    m_lastSummary = summary;
    m_lastVerdict = verdict;
    m_running = false;
    m_progress = cancelled ? m_progress : 1.0;
    m_status = cancelled ? "Abgebrochen" : "Fertig";
    emit runningChanged();
    emit progressChanged();
    emit summaryChanged();
    emit finished(m_lastRunId);
}
