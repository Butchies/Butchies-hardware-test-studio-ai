#pragma once
#include <QDateTime>
#include <QMutex>
#include <QObject>
#include <QVariantList>
#include <atomic>
#include <functional>
#include <thread>
#include <vector>

class Database;
class HardwareInfo;
class SensorMonitor;
class AiAnalyzer;

// Plant und führt die Tests aus (CPU, Arbeitsspeicher, jede Grafikkarte einzeln und gemeinsam,
// Laufwerk, Dauertest, Windows-Ereignisse), speichert alles in der Datenbank.
class BenchmarkController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY runningChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString status READ status NOTIFY progressChanged)
    Q_PROPERTY(QVariantList rows READ rows NOTIFY rowsChanged)
    Q_PROPERTY(QString lastSummary READ lastSummary NOTIFY summaryChanged)
    Q_PROPERTY(QString lastVerdict READ lastVerdict NOTIFY summaryChanged)
    Q_PROPERTY(qint64 lastRunId READ lastRunId NOTIFY summaryChanged)
public:
    BenchmarkController(Database *db, HardwareInfo *hw, SensorMonitor *sensors, AiAnalyzer *ai,
                        QObject *parent = nullptr);
    ~BenchmarkController() override;

    bool running() const { return m_running; }
    QString mode() const { return m_mode; }
    double progress() const { return m_progress; }
    QString status() const { return m_status; }
    QVariantList rows() const { return m_rows; }
    QString lastSummary() const { return m_lastSummary; }
    QString lastVerdict() const { return m_lastVerdict; }
    qint64 lastRunId() const { return m_lastRunId; }

    // mode: "cpu", "gpu", "speicher", "stabil", "alles"
    Q_INVOKABLE void start(const QString &mode, int minutes);
    Q_INVOKABLE void stop();

signals:
    void runningChanged();
    void progressChanged();
    void rowsChanged();
    void summaryChanged();
    void finished(qint64 runId);

private:
    struct Extra {
        QString device, test, unit, status, detail;
        double value = 0;
    };
    struct Outcome {
        double value = 0;
        QString unit, status = "ok", detail, display;
        QList<Extra> extras;
    };
    using Prog = std::function<void(double)>;
    struct Step {
        QString group, device, name, tool;
        double weight = 10;
        std::function<Outcome(std::atomic_bool &, const Prog &)> fn;
    };

    void buildPlan(const QString &mode, int minutes);
    void addDrivers();
    void addCpu();
    void addGpu();
    void addMemory();
    void addDisk();
    void addStability(int minutes);
    void addEvents();
    void work();
    void onStepStarted(int i);
    void onStepProgress(int i, double p);
    void onStepFinished(int i, const Outcome &o);
    void onDone(bool cancelled);
    void setRow(int i, const QString &state, const QString &result, const QString &status, double pct);

    Database *m_db;
    HardwareInfo *m_hw;
    SensorMonitor *m_sensors;
    AiAnalyzer *m_ai;

    std::vector<Step> m_steps;
    QList<int> m_adapters;
    QStringList m_gpuNames;
    double m_totalWeight = 1, m_doneWeight = 0;
    std::atomic_bool m_cancel{ false };
    std::thread *m_thread = nullptr;
    bool m_running = false;
    QString m_mode, m_status;
    double m_progress = 0;
    QVariantList m_rows;
    qint64 m_runId = -1, m_lastRunId = -1;
    QString m_lastSummary, m_lastVerdict;
    QDateTime m_startedAt;

    QMutex m_evMutex;
    QVariantList m_pendingEvents;
};
