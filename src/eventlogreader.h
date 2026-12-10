#pragma once
#include <QDateTime>
#include <QVariantList>

namespace EventLogReader {

// Liest Kritisch/Fehler/Warnung aus "System" und "Anwendung" (Windows). Blockierend – im Hintergrund aufrufen.
// Felder je Eintrag: ts, log, provider, id, level, message
QVariantList read(const QDateTime &since, int maxEvents = 400);

} // namespace EventLogReader
