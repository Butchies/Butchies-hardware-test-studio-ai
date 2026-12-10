#pragma once
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVector>

// Läuft nur im 3D-Test-Kindprozess: zählt gerenderte Bilder und schreibt am Ende das Ergebnis.
class GpuSceneRunner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double mode READ mode CONSTANT)
    Q_PROPERTY(double load READ load CONSTANT)
public:
    GpuSceneRunner(int scene, int seconds, const QString &outFile, QObject *parent = nullptr);
    double mode() const { return m_scene == 2 ? 1.0 : 0.0; }
    double load() const { return m_scene == 3 ? 2.0 : 1.0; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void frame();

private:
    void finish();

    int m_scene, m_seconds;
    QString m_out;
    QElapsedTimer m_clock;
    QTimer m_end;
    bool m_started = false;
    qint64 m_frames = 0, m_secFrames = 0, m_lastSec = 0;
    QVector<double> m_perSecond;
};
