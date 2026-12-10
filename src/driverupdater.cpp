#include "driverupdater.h"
#include "common.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace DriverUpdater {

static const char *kScript = R"PS(
$ErrorActionPreference='Stop'
$res=[ordered]@{ok=$false;titles=@();installed=@();failed=@();reboot=$false;error=''}
try {
  $session = New-Object -ComObject Microsoft.Update.Session
  $searcher = $session.CreateUpdateSearcher()
  $found = $searcher.Search("IsInstalled=0 and Type='Driver' and IsHidden=0")
  $coll = New-Object -ComObject Microsoft.Update.UpdateColl
  foreach ($u in $found.Updates) { $res.titles += [string]$u.Title; [void]$coll.Add($u) }
  $res.ok=$true
  if ($INSTALL -and $coll.Count -gt 0) {
    foreach ($u in $coll) { if (-not $u.EULAAccepted) { $u.AcceptEula() } }
    $dl = $session.CreateUpdateDownloader(); $dl.Updates = $coll; [void]$dl.Download()
    $ready = New-Object -ComObject Microsoft.Update.UpdateColl
    foreach ($u in $coll) { if ($u.IsDownloaded) { [void]$ready.Add($u) } }
    if ($ready.Count -gt 0) {
      $inst = $session.CreateUpdateInstaller(); $inst.Updates = $ready
      $r = $inst.Install()
      $res.reboot = [bool]$r.RebootRequired
      for ($i=0; $i -lt $ready.Count; $i++) {
        $code = $r.GetUpdateResult($i).ResultCode
        if ($code -eq 2 -or $code -eq 3) { $res.installed += [string]$ready.Item($i).Title } else { $res.failed += [string]$ready.Item($i).Title }
      }
    }
    foreach ($t in $res.titles) { if (($res.installed -notcontains $t) -and ($res.failed -notcontains $t)) { $res.failed += $t } }
  }
} catch { $res.error = $_.Exception.Message }
$res | ConvertTo-Json -Compress -Depth 4
)PS";

Result parse(const QByteArray &json)
{
    Result r;
    const QJsonObject o = QJsonDocument::fromJson(json.mid(json.indexOf('{'))).object();
    if (o.isEmpty()) {
        r.error = "Keine auswertbare Antwort von Windows Update";
        return r;
    }
    auto list = [&](const char *k) {
        QStringList l;
        const QJsonValue v = o.value(k);
        if (v.isArray())
            for (const QJsonValue &x : v.toArray()) l << x.toString();
        else if (v.isString())
            l << v.toString();   // PowerShell macht aus einem Element manchmal einen String
        return l;
    };
    const QStringList titles = list("titles"), inst = list("installed"), failed = list("failed");
    r.ok = o.value("ok").toBool() && o.value("error").toString().isEmpty();
    r.error = o.value("error").toString();
    r.pending = titles.size();
    r.installed = inst.size();
    r.failed = failed.size();
    r.rebootRequired = o.value("reboot").toBool();
    QStringList d;
    for (const QString &t : titles)
        d << (inst.contains(t) ? "✓ " : (failed.contains(t) ? "✗ " : "• ")) + t;
    r.detail = d.join("\n");
    return r;
}

Result run(bool install, std::atomic_bool &cancel)
{
#ifdef Q_OS_WIN
    QString out;
    const QString script = QString("$INSTALL=%1\n").arg(install ? "$true" : "$false") + QString::fromLatin1(kScript);
    const int code = Common::runPowerShell(script, &out, install ? 45 * 60 * 1000 : 10 * 60 * 1000, &cancel);
    if (code == -3) {
        Result r;
        r.error = "abgebrochen";
        return r;
    }
    if (code == -2) {
        Result r;
        r.error = "Windows Update hat nicht rechtzeitig geantwortet";
        return r;
    }
    return parse(out.toUtf8());
#else
    Q_UNUSED(install) Q_UNUSED(cancel) Q_UNUSED(kScript)
    Result r;
    r.error = "Treiberprüfung gibt es nur unter Windows";
    return r;
#endif
}

} // namespace DriverUpdater
