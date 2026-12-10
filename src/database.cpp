#include "database.h"
#include "common.h"

#include <QDebug>
#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTextStream>

Database::Database(QObject *parent) : QObject(parent) {}

bool Database::open()
{
    m_path = Common::dataDir() + "/ergebnisse.db";
    m_db = QSqlDatabase::addDatabase("QSQLITE", "hts");
    m_db.setDatabaseName(m_path);
    if (!m_db.open()) {
        qWarning() << "Datenbank konnte nicht geöffnet werden:" << m_db.lastError().text();
        return false;
    }
    exec("PRAGMA journal_mode=WAL");
    exec("PRAGMA foreign_keys=ON");
    exec("CREATE TABLE IF NOT EXISTS runs ("
         "id INTEGER PRIMARY KEY AUTOINCREMENT, started TEXT, finished TEXT, kind TEXT,"
         "hardware TEXT, verdict TEXT, summary TEXT)");
    exec("CREATE TABLE IF NOT EXISTS results ("
         "id INTEGER PRIMARY KEY AUTOINCREMENT, run_id INTEGER REFERENCES runs(id) ON DELETE CASCADE,"
         "ts TEXT, device TEXT, test TEXT, value REAL, unit TEXT, status TEXT, detail TEXT)");
    exec("CREATE TABLE IF NOT EXISTS events ("
         "id INTEGER PRIMARY KEY AUTOINCREMENT, run_id INTEGER REFERENCES runs(id) ON DELETE CASCADE,"
         "ts TEXT, log TEXT, provider TEXT, event_id INTEGER, level TEXT, message TEXT,"
         "titel TEXT, erklaerung TEXT, ursache TEXT, schritte TEXT)");
    exec("CREATE TABLE IF NOT EXISTS samples ("
         "run_id INTEGER REFERENCES runs(id) ON DELETE CASCADE, ts TEXT, name TEXT, value REAL)");
    exec("CREATE INDEX IF NOT EXISTS idx_results_run ON results(run_id)");
    exec("CREATE INDEX IF NOT EXISTS idx_events_run ON events(run_id)");
    exec("CREATE INDEX IF NOT EXISTS idx_results_test ON results(device, test)");
    return true;
}

bool Database::exec(const QString &sql, const QVariantList &binds)
{
    QSqlQuery q(m_db);
    q.prepare(sql);
    for (const QVariant &b : binds)
        q.addBindValue(b);
    if (!q.exec()) {
        qWarning() << "SQL-Fehler:" << q.lastError().text() << sql;
        return false;
    }
    return true;
}

QVariantList Database::rows(const QString &sql, const QVariantList &binds)
{
    QVariantList out;
    QSqlQuery q(m_db);
    q.prepare(sql);
    for (const QVariant &b : binds)
        q.addBindValue(b);
    if (!q.exec()) {
        qWarning() << "SQL-Fehler:" << q.lastError().text() << sql;
        return out;
    }
    const QSqlRecord rec = q.record();
    while (q.next()) {
        QVariantMap m;
        for (int i = 0; i < rec.count(); ++i)
            m.insert(rec.fieldName(i), q.value(i));
        out << m;
    }
    return out;
}

qint64 Database::beginRun(const QString &kind, const QString &hardwareJson)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO runs(started, kind, hardware) VALUES(?,?,?)");
    q.addBindValue(Common::nowIso());
    q.addBindValue(kind);
    q.addBindValue(hardwareJson);
    if (!q.exec())
        return -1;
    emit changed();
    return q.lastInsertId().toLongLong();
}

void Database::finishRun(qint64 id, const QString &verdict, const QString &summary)
{
    exec("UPDATE runs SET finished=?, verdict=?, summary=? WHERE id=?",
         { Common::nowIso(), verdict, summary, id });
    emit changed();
}

void Database::addResult(qint64 runId, const QString &device, const QString &test, double value,
                         const QString &unit, const QString &status, const QString &detail)
{
    exec("INSERT INTO results(run_id, ts, device, test, value, unit, status, detail) "
         "VALUES(?,?,?,?,?,?,?,?)",
         { runId, Common::nowIso(), device, test, value, unit, status, detail });
    emit changed();
}

void Database::addEvent(qint64 runId, const QVariantMap &e)
{
    exec("INSERT INTO events(run_id, ts, log, provider, event_id, level, message, titel, "
         "erklaerung, ursache, schritte) VALUES(?,?,?,?,?,?,?,?,?,?,?)",
         { runId, e.value("ts"), e.value("log"), e.value("provider"), e.value("id"),
           e.value("level"), e.value("message"), e.value("titel"), e.value("erklaerung"),
           e.value("ursache"), e.value("schritte") });
}

void Database::addSample(qint64 runId, const QString &name, double value)
{
    exec("INSERT INTO samples(run_id, ts, name, value) VALUES(?,?,?,?)",
         { runId, Common::nowIso(), name, value });
}

QVariantList Database::runs(int limit)
{
    return rows("SELECT r.id, r.started, r.finished, r.kind, r.verdict, r.summary, "
                "(SELECT COUNT(*) FROM results x WHERE x.run_id=r.id) AS n_results, "
                "(SELECT COUNT(*) FROM events e WHERE e.run_id=r.id) AS n_events "
                "FROM runs r ORDER BY r.id DESC LIMIT ?",
                { limit });
}

QVariantMap Database::run(qint64 runId)
{
    const QVariantList l = rows("SELECT * FROM runs WHERE id=?", { runId });
    return l.isEmpty() ? QVariantMap() : l.first().toMap();
}

QVariantList Database::results(qint64 runId)
{
    return rows("SELECT * FROM results WHERE run_id=? ORDER BY id", { runId });
}

QVariantList Database::events(qint64 runId)
{
    return rows("SELECT * FROM events WHERE run_id=? ORDER BY ts DESC", { runId });
}

QVariantList Database::trend(const QString &device, const QString &test, qint64 beforeRunId,
                             int limit)
{
    return rows("SELECT run_id, ts, value FROM results WHERE device=? AND test=? AND run_id<? "
                "AND status!='fehler' ORDER BY id DESC LIMIT ?",
                { device, test, beforeRunId, limit });
}

void Database::deleteRun(qint64 runId)
{
    exec("DELETE FROM results WHERE run_id=?", { runId });
    exec("DELETE FROM events WHERE run_id=?", { runId });
    exec("DELETE FROM samples WHERE run_id=?", { runId });
    exec("DELETE FROM runs WHERE id=?", { runId });
    emit changed();
}

QString Database::exportCsv(qint64 runId)
{
    const QString file = Common::dataDir() + QString("/lauf_%1.csv").arg(runId);
    QFile f(file);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return QString();
    QTextStream s(&f);
    s.setEncoding(QStringConverter::Utf8);
    s.setGenerateByteOrderMark(true);
    s << "Gerät;Test;Wert;Einheit;Status;Details\n";
    for (const QVariant &v : results(runId)) {
        const QVariantMap m = v.toMap();
        auto q = [](QString t) { return "\"" + t.replace('"', "\"\"") + "\""; };
        s << q(m["device"].toString()) << ';' << q(m["test"].toString()) << ';'
          << QString::number(m["value"].toDouble(), 'f', 2).replace('.', ',') << ';'
          << q(m["unit"].toString()) << ';' << q(m["status"].toString()) << ';'
          << q(m["detail"].toString()) << '\n';
    }
    return file;
}
