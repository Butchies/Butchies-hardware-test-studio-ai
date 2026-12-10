#include "aianalyzer.h"
#include "database.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QSettings>
#include <algorithm>

AiAnalyzer::AiAnalyzer(Database *db, QObject *parent) : QObject(parent), m_db(db)
{
    QFile f(":/HTS/data/wissen.json");
    if (f.open(QIODevice::ReadOnly))
        m_kb = QJsonDocument::fromJson(f.readAll()).array();
}

QString AiAnalyzer::aiUrl() const
{
    return QSettings().value("ai/url", "http://127.0.0.1:11434").toString();
}
void AiAnalyzer::setAiUrl(const QString &u)
{
    QSettings().setValue("ai/url", u.trimmed());
    emit settingsChanged();
}
QString AiAnalyzer::aiModel() const
{
    return QSettings().value("ai/model", "").toString();
}
void AiAnalyzer::setAiModel(const QString &m)
{
    QSettings().setValue("ai/model", m.trimmed());
    emit settingsChanged();
}

QVariantMap AiAnalyzer::explain(const QString &provider, int id, const QString &level,
                                const QString &message) const
{
    Q_UNUSED(message)
    QVariantMap out;
    const QString p = provider.toLower();
    QJsonObject best;
    int bestScore = 0;
    for (const QJsonValue &v : m_kb) {
        const QJsonObject o = v.toObject();
        const QString kp = o["provider"].toString().toLower();
        if (!p.contains(kp))
            continue;
        const int kid = o["id"].toInt();
        const int score = (kid == id) ? 2 : (kid == 0 ? 1 : 0);
        if (score > bestScore) {
            bestScore = score;
            best = o;
        }
    }
    if (bestScore > 0) {
        out["titel"] = best["titel"].toString();
        out["erklaerung"] = best["bedeutung"].toString();
        out["ursache"] = best["ursache"].toString();
        out["schritte"] = best["schritte"].toString();
        out["bekannt"] = true;
        return out;
    }
    // Allgemeine Einschätzung nach Stufe und Quelle
    out["bekannt"] = false;
    out["titel"] = QString("%1 von %2 (ID %3)").arg(level, provider).arg(id);
    out["erklaerung"] = level == "Warnung"
        ? "Windows meldet einen Hinweis, der nicht zwingend ein Problem bedeutet."
        : "Windows meldet einen Fehler dieser Komponente. Zu dieser Meldung gibt es noch keinen eigenen Eintrag in der Wissensbasis.";
    out["ursache"] = "Die genaue Ursache lässt sich aus der Meldung allein nicht sicher bestimmen. "
                     "Prüfe, ob der Fehler zusammen mit Abstürzen, Neustarts oder Testfehlern auftritt.";
    out["schritte"] = "1. Prüfen, ob die Meldung wiederholt auftritt. 2. Treiber und Windows aktualisieren. "
                      "3. Den Stabilitätstest laufen lassen. 4. Optional die lokale KI um eine genauere Analyse bitten.";
    return out;
}

QString AiAnalyzer::summarize(qint64 runId, QString *verdict)
{
    const QVariantList res = m_db->results(runId);
    const QVariantList ev = m_db->events(runId);
    QStringList problems, notes, good;
    int bad = 0, warn = 0;
    bool perfDrop = false;
    for (const QVariant &v : res) {
        const QVariantMap r = v.toMap();
        const QString st = r["status"].toString();
        const QString name = r["device"].toString() + " – " + r["test"].toString();
        const QString det = r["detail"].toString();
        if (st == "fehler") {
            ++bad;
            problems << "• " + name + (det.isEmpty() ? "" : ": " + det);
        } else if (st == "warnung") {
            ++warn;
            notes << "• " + name + (det.isEmpty() ? "" : ": " + det);
        }
        // Vergleich mit früheren Messungen derselben Art
        const QString unit = r["unit"].toString();
        if (unit == "Punkte" || unit == "FPS" || unit == "GB/s" || unit == "MiB/s" || unit == "MIPS") {
            const QVariantList t = m_db->trend(r["device"].toString(), r["test"].toString(), runId, 8);
            if (t.size() >= 2) {
                QList<double> vals;
                for (const QVariant &x : t)
                    vals << x.toMap()["value"].toDouble();
                std::sort(vals.begin(), vals.end());
                const double median = vals[vals.size() / 2];
                const double now = r["value"].toDouble();
                if (median > 0 && now < median * 0.9) {
                    notes << QString("• %1: %2 % unter dem Durchschnitt früherer Messungen – mögliche Ursache: Drosselung, Hintergrundlast oder neue Treiber.")
                                 .arg(name)
                                 .arg(int(100.0 - now / median * 100.0));
                    perfDrop = true;
                    if (st == "ok")
                        ++warn;
                }
            }
        }
    }
    int crit = 0, err = 0;
    QStringList evLines;
    for (const QVariant &v : ev) {
        const QVariantMap e = v.toMap();
        if (e["level"] == "Kritisch")
            ++crit;
        else if (e["level"] == "Fehler")
            ++err;
        if (evLines.size() < 4 && e["level"] != "Warnung")
            evLines << "• " + e["titel"].toString() + " (" + e["provider"].toString() + " " + e["event_id"].toString() + ")";
    }
    QString v = "ok";
    if (bad > 0 || crit > 0)
        v = "fehler";
    else if (warn > 0 || err > 0)
        v = "warnung";
    if (verdict)
        *verdict = v;

    QString t;
    if (v == "ok")
        t = "Ergebnis: Alles in Ordnung. Es wurden keine Fehler oder Auffälligkeiten festgestellt.\n";
    else if (v == "warnung")
        t = "Ergebnis: Es gibt Auffälligkeiten, aber keinen eindeutigen Defekt.\n";
    else
        t = "Ergebnis: Es wurden Fehler festgestellt, die du dir ansehen solltest.\n";
    if (!problems.isEmpty())
        t += "\nFehler:\n" + problems.join("\n") + "\n";
    if (!notes.isEmpty())
        t += "\nHinweise:\n" + notes.join("\n") + "\n";
    if (!ev.isEmpty())
        t += QString("\nWindows-Protokolle: %1 Kritisch, %2 Fehler, %3 Einträge insgesamt.\n").arg(crit).arg(err).arg(ev.size());
    if (!evLines.isEmpty())
        t += evLines.join("\n") + "\n";
    if (bad > 0 || crit > 0 || err > 0 || perfDrop)
        t += "\nEmpfehlung: Temperaturen und Kühlung prüfen, Übertaktung auf Standard zurücksetzen, Treiber und BIOS aktualisieren und den Stabilitätstest wiederholen.";
    return t.trimmed();
}

QString AiAnalyzer::runPrompt(qint64 runId)
{
    QString p = "Analysiere diesen Hardware-Testlauf und nenne die wahrscheinlichsten Ursachen und konkrete nächste Schritte.\n\nMessergebnisse:\n";
    for (const QVariant &v : m_db->results(runId)) {
        const QVariantMap r = v.toMap();
        p += QString("- %1 / %2: %3 %4 [%5] %6\n").arg(r["device"].toString(), r["test"].toString())
                 .arg(r["value"].toDouble(), 0, 'f', 1).arg(r["unit"].toString(), r["status"].toString(), r["detail"].toString());
    }
    const QVariantList ev = m_db->events(runId);
    if (!ev.isEmpty()) {
        p += "\nWindows-Ereignisse:\n";
        int n = 0;
        for (const QVariant &v : ev) {
            const QVariantMap e = v.toMap();
            p += QString("- [%1] %2 ID %3: %4\n").arg(e["level"].toString(), e["provider"].toString(),
                                                       e["event_id"].toString(), e["message"].toString().left(200));
            if (++n >= 25)
                break;
        }
    }
    return p;
}

void AiAnalyzer::askLocal(const QString &prompt)
{
    if (m_busy)
        return;
    QString base = aiUrl();
    while (base.endsWith('/'))
        base.chop(1);
    QNetworkRequest req(QUrl(base + "/v1/chat/completions"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setTransferTimeout(180000);
    QJsonObject sys{ { "role", "system" },
                     { "content", "Du bist ein erfahrener Hardware- und Windows-Diagnose-Assistent. "
                                  "Antworte immer auf Deutsch, klar und knapp. Nenne Ursachen nach Wahrscheinlichkeit "
                                  "und konkrete Schritte. Erfinde keine Messwerte." } };
    QJsonObject usr{ { "role", "user" }, { "content", prompt } };
    QJsonObject body{ { "messages", QJsonArray{ sys, usr } }, { "temperature", 0.2 }, { "stream", false } };
    if (!aiModel().isEmpty())
        body["model"] = aiModel();
    m_busy = true;
    emit busyChanged();
    QNetworkReply *r = m_net.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(r, &QNetworkReply::finished, this, [this, r] {
        r->deleteLater();
        m_busy = false;
        emit busyChanged();
        if (r->error() != QNetworkReply::NoError) {
            emit failed("Die lokale KI ist nicht erreichbar (" + r->errorString()
                        + "). Adresse unter Einstellungen prüfen. Die eingebaute Analyse funktioniert weiterhin.");
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(r->readAll()).object();
        const QString text = o["choices"].toArray().first().toObject()["message"].toObject()["content"].toString();
        if (text.isEmpty())
            emit failed("Die lokale KI hat keine Antwort geliefert.");
        else
            emit answered(text.trimmed());
    });
}
