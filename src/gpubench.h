#pragma once
#include <QList>
#include <QString>
#include <atomic>

namespace GpuBench {

struct SceneResult {
    bool ok = false;
    double avgFps = 0, minFps = 0, maxFps = 0;
    double seconds = 0;
    QString error;
};

// Startet den 3D-Test als eigenen Prozess pro Grafikkarte (Adapter-Nummer), alle gleichzeitig.
// scene: 1 = Landschaft, 2 = Kugelfeld, 3 = Dauerlast
QList<SceneResult> run(const QList<int> &adapters, int scene, int seconds, std::atomic_bool &cancel);

} // namespace GpuBench
