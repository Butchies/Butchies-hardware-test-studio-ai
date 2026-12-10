#pragma once
#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>

// SQLite-Datenbank: Testläufe, Messergebnisse (CPU, GPU, Speicher, Laufwerke),
// Windows-Fehlerprotokolle samt KI-Erklärung und Sensor-Verläufe.
class Database : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString path READ path CONSTANT)
public:
    explicit Database(QObject *parent = nullptr);
    bool open();
    QString path() const { return m_path; }

    Q_INVOKABLE qint64 beginRun(const QString &kind, const QString &hardwareJson);
    Q_INVOKABLE void finishRun(qint64 id, const QString &verdict, const QString &summary);
    Q_INVOKABLE void addResult(qint64 runId, const QString &device, const QString &test,
                               double value, const QString &unit, const QString &status,
                               const QString &detail);
    Q_INVOKABLE void addEvent(qint64 runId, const QVariantMap &e);
    Q_INVOKABLE void addSample(qint64 runId, const QString &name, double value);

    Q_INVOKABLE QVariantList runs(int limit = 200);
    Q_INVOKABLE QVariantMap run(qint64 runId);
    Q_INVOKABLE QVariantList results(qint64 runId);
    Q_INVOKABLE QVariantList events(qint64 runId);
    Q_INVOKABLE QVariantList trend(const QString &device, const QString &test, qint64 beforeRunId,
                                   int limit = 10);
    Q_INVOKABLE void deleteRun(qint64 runId);
    Q_INVOKABLE QString exportCsv(qint64 runId);

signals:
    void changed();

private:
    QVariantList rows(const QString &sql, const QVariantList &binds = {});
    bool exec(const QString &sql, const QVariantList &binds = {});

    QSqlDatabase m_db;
    QString m_path;
};
