#pragma once
#include <QtGlobal>
#include <atomic>
#include <functional>

// Eigene CPU- und Speichertests (ohne Fremdprogramme).
namespace CpuBench {

using Progress = std::function<void(double)>;

// Rechenleistung in "Punkten" (Millionen Rechenrunden pro Sekunde x 10), nur ein Thread
double singleCore(std::atomic_bool &cancel, int ms);
// Gleiche Last auf allen Threads, Summe der Punkte
double multiCore(std::atomic_bool &cancel, int ms, int threads);
// Dauerlast mit Ergebnisprüfung. Rückgabe: Anzahl Rechenfehler (0 = in Ordnung)
quint64 stress(std::atomic_bool &cancel, int ms, int threads, const Progress &prog);
// Speicherdurchsatz in GB/s
double memoryBandwidth(std::atomic_bool &cancel);
// Muster-Test (Nullen, Einsen, 0x55/0xAA, Adressmuster). Rückgabe: Anzahl Bitfehler-Wörter
quint64 memoryPatternTest(std::atomic_bool &cancel, quint64 bytes, int passes, const Progress &prog);

} // namespace CpuBench
