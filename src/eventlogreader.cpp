#include "eventlogreader.h"
#include "common.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace EventLogReader {

QVariantList read(const QDateTime &since, int maxEvents)
{
    QVariantList list;
    QString out;
    const QString ps = QString(
        "$ErrorActionPreference='SilentlyContinue';"
        "$s=[datetime]'%1';"
        "$e=@(Get-WinEvent -FilterHashtable @{LogName='System','Application';Level=1,2,3;StartTime=$s} -MaxEvents %2);"
        "$r=@($e | ForEach-Object { [pscustomobject]@{ t=$_.TimeCreated.ToString('s'); log=$_.LogName;"
        " prov=$_.ProviderName; id=$_.Id; lvl=$_.Level; msg=(([string]$_.Message) -replace '\\s+',' ') } });"
        "ConvertTo-Json -InputObject $r -Compress")
        .arg(since.toString("yyyy-MM-ddTHH:mm:ss"))
        .arg(maxEvents);
    if (Common::runPowerShell(ps, &out, 120000) != 0)
        return list;
    const QJsonDocument doc = QJsonDocument::fromJson(out.trimmed().toUtf8());
    const QJsonArray arr = doc.isArray() ? doc.array() : QJsonArray{ doc.object() };
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        if (o.isEmpty())
            continue;
        QVariantMap m;
        m["ts"] = o["t"].toString();
        m["log"] = o["log"].toString() == "System" ? "System" : "Anwendung";
        m["provider"] = o["prov"].toString();
        m["id"] = o["id"].toInt();
        const int lvl = o["lvl"].toInt();
        m["level"] = lvl == 1 ? "Kritisch" : (lvl == 2 ? "Fehler" : "Warnung");
        QString msg = o["msg"].toString();
        if (msg.size() > 700)
            msg = msg.left(700) + " …";
        m["message"] = msg;
        list << m;
    }
    return list;
}

} // namespace EventLogReader
