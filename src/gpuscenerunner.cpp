#include "gpuscenerunner.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

GpuSceneRunner::GpuSceneRunner(int scene, int seconds, const QString &outFile, QObject *parent)
    : QObject(parent), m_scene(scene), m_seconds(seconds), m_out(outFile)
{
    m_end.setSingleShot(true);
    connect(&m_end, &QTimer::timeout, this, &GpuSceneRunner::finish);
}

void GpuSceneRunner::start()
{
    if (m_started)
        return;
    m_started = true;
    m_clock.start();
    m_end.start(m_seconds * 1000);
}

void GpuSceneRunner::frame()
{
    if (!m_started)
        return;
    ++m_frames;
    ++m_secFrames;
    const qint64 sec = m_clock.elapsed() / 1000;
    if (sec > m_lastSec) {
        m_perSecond << double(m_secFrames) / double(sec - m_lastSec);
        m_secFrames = 0;
        m_lastSec = sec;
    }
}

void GpuSceneRunner::finish()
{
    const double secs = std::max(0.001, m_clock.elapsed() / 1000.0);
    QVector<double> v = m_perSecond;
    if (v.size() > 2)
        v.removeFirst();   // erste Sekunde (Aufwärmen) nicht werten
    double mn = 0, mx = 0;
    if (!v.isEmpty()) {
        mn = *std::min_element(v.begin(), v.end());
        mx = *std::max_element(v.begin(), v.end());
    }
    QJsonObject o;
    o["frames"] = double(m_frames);
    o["seconds"] = secs;
    o["avgFps"] = double(m_frames) / secs;
    o["minFps"] = mn;
    o["maxFps"] = mx;
    QFile f(m_out);
    if (f.open(QIODevice::WriteOnly))
        f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
    QCoreApplication::exit(m_frames > 0 ? 0 : 2);
}
