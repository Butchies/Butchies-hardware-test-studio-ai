#pragma once
#include <QObject>
#include <QVariantList>
#include <thread>

// Erkennt Prozessor, Arbeitsspeicher, Grafikkarten (alle, mit Adapter-Nummer) und Laufwerke.
class HardwareInfo : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString cpuName READ cpuName NOTIFY changed)
    Q_PROPERTY(int threads READ threads NOTIFY changed)
    Q_PROPERTY(double ramGb READ ramGb NOTIFY changed)
    Q_PROPERTY(QVariantList gpus READ gpus NOTIFY changed)
    Q_PROPERTY(QVariantList disks READ disks NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
public:
    explicit HardwareInfo(QObject *parent = nullptr);
    ~HardwareInfo() override;

    QString cpuName() const { return m_cpu; }
    int threads() const { return m_threads; }
    double ramGb() const { return m_ramGb; }
    QVariantList gpus() const { return m_gpus; }
    QVariantList disks() const { return m_disks; }
    bool ready() const { return m_ready; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QString toJson() const;

signals:
    void changed();

private:
    void apply(const QString &cpu, int threads, const QVariantList &disks);

    QString m_cpu;
    int m_threads = 0;
    double m_ramGb = 0;
    QVariantList m_gpus;
    QVariantList m_disks;
    bool m_ready = false;
    std::thread *m_thread = nullptr;
};
