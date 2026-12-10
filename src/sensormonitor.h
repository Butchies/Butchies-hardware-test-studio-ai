#pragma once
#include <QMutex>
#include <QNetworkAccessManager>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>

// Liest Temperaturen, Takt, Leistung und Auslastung aus LibreHardwareMonitor
// (Web-Server auf 127.0.0.1:8085, wird vom Programm im Hintergrund gestartet).
class SensorMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY updated)
    Q_PROPERTY(double cpuTemp READ cpuTemp NOTIFY updated)
    Q_PROPERTY(double cpuClock READ cpuClock NOTIFY updated)
    Q_PROPERTY(double cpuPower READ cpuPower NOTIFY updated)
    Q_PROPERTY(double cpuLoad READ cpuLoad NOTIFY updated)
    Q_PROPERTY(double ramUsedGb READ ramUsedGb NOTIFY updated)
    Q_PROPERTY(double ramTotalGb READ ramTotalGb NOTIFY updated)
    Q_PROPERTY(double ramPercent READ ramPercent NOTIFY updated)
    Q_PROPERTY(QVariantList gpus READ gpus NOTIFY updated)
    Q_PROPERTY(QVariantList tempHistory READ tempHistory NOTIFY updated)
public:
    struct Snapshot {
        double maxCpuTemp = 0;
        QList<double> maxGpuTemp;
        double minCpuClock = 0, maxCpuPower = 0;
    };

    explicit SensorMonitor(QObject *parent = nullptr);
    ~SensorMonitor() override;

    bool available() const { return m_available; }
    double cpuTemp() const { return m_cpuTemp; }
    double cpuClock() const { return m_cpuClock; }
    double cpuPower() const { return m_cpuPower; }
    double cpuLoad() const { return m_cpuLoad; }
    double ramUsedGb() const { return m_ramUsed; }
    double ramTotalGb() const { return m_ramTotal; }
    double ramPercent() const { return m_ramTotal > 0 ? m_ramUsed / m_ramTotal * 100.0 : 0; }
    QVariantList gpus() const { return m_gpus; }
    QVariantList tempHistory() const { return m_history; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void resetMax();
    Snapshot snapshot() const;   // thread-sicher, für den Testablauf

signals:
    void updated();
    void sample(const QString &name, double value);

private:
    void poll();
    void parse(const QByteArray &json);
    void readRam();

    QNetworkAccessManager m_net;
    QTimer m_timer;
    QProcess *m_helper = nullptr;
    bool m_available = false;
    int m_failures = 0;
    double m_ramUsed = 0, m_ramTotal = 0;
    double m_cpuTemp = 0, m_cpuClock = 0, m_cpuPower = 0, m_cpuLoad = 0;
    QVariantList m_gpus;
    QVariantList m_history;
    mutable QMutex m_mutex;
    Snapshot m_snap;
};
