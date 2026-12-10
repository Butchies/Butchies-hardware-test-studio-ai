#pragma once
#include <QString>
#include <atomic>

// Eingebundene Fremdwerkzeuge (liegen im Installer unter tools/): 7-Zip und DiskSpd.
namespace ToolRunner {

struct Out {
    bool ok = false;
    double value = 0;
    QString detail;
    QString error;
};

Out sevenZipBenchmark(std::atomic_bool &cancel);                    // Wertung in MIPS
Out diskBenchmark(const QString &drive, int seconds, std::atomic_bool &cancel);   // MiB/s gesamt
// FurMark 2 (kostenlos für Privatnutzer): Vulkan-Demo auf einer bestimmten Grafikkarte, Ergebnis in FPS
Out furmarkBenchmark(int gpuIndex, int seconds, std::atomic_bool &cancel);
// Liest Bildraten aus dem Textausgabe von FurMark (für Tests öffentlich)
bool parseFurmarkOutput(const QString &text, double *avgFps, double *score);

} // namespace ToolRunner
