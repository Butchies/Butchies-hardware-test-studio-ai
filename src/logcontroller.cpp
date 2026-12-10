#include "logcontroller.h"
#include "aianalyzer.h"
#include "database.h"
#include "eventlogreader.h"

#include <QDateTime>
#include <QMetaObject>

LogController::LogController(Database *db, AiAnalyzer *ai, QObject *parent)
    : QObject(parent), m_db(db), m_ai(ai)
{
}

LogController::~LogController()
{
    if (m_thread) {
        m_thread->join();
        delete m_thread;
    }
}

bool LogController::supported() const
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

void LogController::refresh(int days)
{
    if (m_busy)
        return;
    if (m_thread) {
        m_thread->join();
        delete m_thread;
        m_thread = nullptr;
    }
    m_busy = true;
    emit changed();
    const QDateTime since = QDateTime::currentDateTime().addDays(-std::max(1, days));
    m_thread = new std::thread([this, since] {
        const QVariantList raw = EventLogReader::read(since, 500);
        QMetaObject::invokeMethod(this, [this, raw] {
            QVariantList list;
            int crit = 0, err = 0, warn = 0;
            for (const QVariant &v : raw) {
                QVariantMap e = v.toMap();
                const QVariantMap x = m_ai->explain(e["provider"].toString(), e["id"].toInt(),
                                                     e["level"].toString(), e["message"].toString());
                for (auto it = x.begin(); it != x.end(); ++it)
                    e.insert(it.key(), it.value());
                list << e;
                const QString l = e["level"].toString();
                if (l == "Kritisch") ++crit; else if (l == "Fehler") ++err; else ++warn;
            }
            m_events = list;
            m_summary = list.isEmpty()
                ? "Keine Kritisch-, Fehler- oder Warnmeldungen im gewählten Zeitraum gefunden."
                : QString("%1 Einträge: %2 kritisch, %3 Fehler, %4 Warnungen.").arg(list.size()).arg(crit).arg(err).arg(warn);
            // Lauf in der Datenbank ablegen (Verlauf)
            const qint64 id = m_db->beginRun("protokoll", "{}");
            for (const QVariant &v : list)
                m_db->addEvent(id, v.toMap());
            m_db->finishRun(id, crit ? "fehler" : (err || warn ? "warnung" : "ok"), m_summary);
            m_busy = false;
            emit changed();
        }, Qt::QueuedConnection);
    });
}

QString LogController::promptFor(int index) const
{
    if (index < 0 || index >= m_events.size())
        return QString();
    const QVariantMap e = m_events[index].toMap();
    return QString("Erkläre diesen Windows-Ereigniseintrag und sage, ob er auf ein Hardwareproblem hindeutet.\n"
                   "Quelle: %1, Ereignis-ID: %2, Stufe: %3, Protokoll: %4\nMeldung: %5")
        .arg(e["provider"].toString(), e["id"].toString(), e["level"].toString(), e["log"].toString(),
             e["message"].toString());
}

QString LogController::promptOverall() const
{
    QString p = "Das sind die letzten Fehler und Warnungen aus den Windows-Protokollen. "
                "Finde Zusammenhänge, nenne die wahrscheinlichste Ursache für Abstürze/Instabilität "
                "und gib konkrete nächste Schritte.\n\n";
    int n = 0;
    for (const QVariant &v : m_events) {
        const QVariantMap e = v.toMap();
        p += QString("- %1 [%2] %3 ID %4: %5\n").arg(e["ts"].toString(), e["level"].toString(), e["provider"].toString(),
                                                      e["id"].toString(), e["message"].toString().left(160));
        if (++n >= 40)
            break;
    }
    return p;
}
