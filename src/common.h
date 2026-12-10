#pragma once
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <atomic>

namespace Common {

quint64 totalRamBytes();
quint64 usedRamBytes();   // belegter Arbeitsspeicher (gesamt minus verfügbar)
QString toolsDir();
QString dataDir();   // Ordner für Datenbank und Einstellungen
QString nowIso();

// Rückgabe: Exit-Code, -1 = Start fehlgeschlagen, -2 = Zeitüberschreitung, -3 = abgebrochen
int runProcess(const QString &program, const QStringList &args, QString *out, int timeoutMs,
               std::atomic_bool *cancel = nullptr);
int runPowerShell(const QString &script, QString *out, int timeoutMs,
                  std::atomic_bool *cancel = nullptr);

} // namespace Common
