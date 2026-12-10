#pragma once
#include <QString>
#include <atomic>

// Prüft über die Windows-Update-Schnittstelle (Microsoft.Update.Session), ob neuere Treiber
// bereitstehen, und installiert sie auf Wunsch. Läuft nur unter Windows.
namespace DriverUpdater {

struct Result {
    bool ok = false;            // Abfrage/Installation konnte durchgeführt werden
    int pending = 0;            // gefundene, noch nicht installierte Treiber
    int installed = 0;          // erfolgreich installiert
    int failed = 0;
    bool rebootRequired = false;
    QString detail;             // Liste der Treiber (deutscher Text)
    QString error;
};

Result run(bool install, std::atomic_bool &cancel);
Result parse(const QByteArray &json);   // für Tests

} // namespace DriverUpdater
