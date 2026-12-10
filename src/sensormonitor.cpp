#include "sensormonitor.h"
#include "common.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QDir>
#include <QFileInfo>

namespace {
struct GpuAcc {
    QString name;
    double temp = 0, load = 0, clock = 0, power = 0, vramUsed = 0;
};
struct Acc {
    double cpuTemp = 0, cpuTempFallback = 0, cpuClock = 0, cpuPower = 0, cpuLoad = 0;
    QList<GpuAcc> gpus;
    bool sawCpu = false;
};

double number(const QString &v)
{
    static const QRegularExpression re("-?\\d+[\\.,]?\\d*");
    const auto m = re.match(v);
    return m.hasMatch() ? m.captured(0).replace(',', '.').toDouble() : 0.0;
}

void walk(const QJsonObject &n, Acc &acc, const QString &hwKind, int gpuIdx, const QString &group)
{
    const QString text = n["Text"].toString();
    const QString image = n["ImageURL"].toString().toLower();
    const QJsonArray children = n["Children"].toArray();
    QString kind = hwKind;
    int gi = gpuIdx;
    if (image.contains("cpu")) {
        kind = "cpu";
    } else if (image.contains("nvidia") || image.contains("ati") || image.contains("amd")
               || image.contains("intel_gpu") || image.contains("gpu")) {
        kind = "gpu";
        GpuAcc g;
        g.name = text;
        acc.gpus << g;
        gi = acc.gpus.size() - 1;
    } else if (image.contains("hdd") || image.contains("ram") || image.contains("mainboard")
               || image.contains("nic")) {
        kind = "other";
    }
    QString grp = group;
    const QString lower = text.toLower();
    if (lower == "temperatures" || lower == "temperaturen")
        grp = "temp";
    else if (lower == "clocks" || lower == "taktraten")
        grp = "clock";
    else if (lower == "powers" || lower == "leistungen")
        grp = "power";
    else if (lower == "load" || lower == "last")
        grp = "load";
    else if (lower == "data" || lower == "smalldata" || lower == "daten")
        grp = "data";

    if (children.isEmpty() && n.contains("Value")) {
        const double v = number(n["Value"].toString());
        if (kind == "cpu") {
            acc.sawCpu = true;
            if (grp == "temp") {
                if (lower.contains("package") || lower.contains("tctl") || lower.contains("tdie"))
                    acc.cpuTemp = qMax(acc.cpuTemp, v);
                else
                    acc.cpuTempFallback = qMax(acc.cpuTempFallback, v);
            } else if (grp == "clock" && lower.contains("core")) {
                acc.cpuClock = qMax(acc.cpuClock, v);
            } else if (grp == "power" && (lower.contains("package") || lower.contains("cpu")))
                acc.cpuPower = qMax(acc.cpuPower, v);
            else if (grp == "load" && lower.contains("total"))
                acc.cpuLoad = v;
        } else if (kind == "gpu" && gi >= 0 && gi < acc.gpus.size()) {
            GpuAcc &g = acc.gpus[gi];
            if (grp == "temp" && lower.contains("core"))
                g.temp = v;
            else if (grp == "temp" && g.temp == 0)
                g.temp = v;
            else if (grp == "clock" && lower.contains("core"))
                g.clock = v;
            else if (grp == "power" && g.power == 0)
                g.power = v;
            else if (grp == "load" && lower.contains("core"))
                g.load = v;
            else if (grp == "data" && lower.contains("memory used"))
                g.vramUsed = v;
        }
    }
    for (const QJsonValue &c : children)
        walk(c.toObject(), acc, kind, gi, grp);
}
} // namespace

SensorMonitor::SensorMonitor(QObject *parent) : QObject(parent)
{
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &SensorMonitor::poll);
}

SensorMonitor::~SensorMonitor()
{
    if (m_helper) {
        m_helper->kill();
        m_helper->waitForFinished(1500);
    }
}

void SensorMonitor::start()
{
#ifdef Q_OS_WIN
    const QString exe = QDir(Common::toolsDir()).filePath("LibreHardwareMonitor/LibreHardwareMonitor.exe");
    if (QFile::exists(exe)) {
        m_helper = new QProcess(this);
        m_helper->setProgram(exe);
        m_helper->setWorkingDirectory(QFileInfo(exe).absolutePath());
        m_helper->start();
    }
#endif
    m_timer.start();
    poll();
}

void SensorMonitor::resetMax()
{
    QMutexLocker l(&m_mutex);
    m_snap = Snapshot();
    m_snap.minCpuClock = 0;
}

SensorMonitor::Snapshot SensorMonitor::snapshot() const
{
    QMutexLocker l(&m_mutex);
    return m_snap;
}

void SensorMonitor::readRam()
{
    m_ramTotal = double(Common::totalRamBytes()) / (1024.0 * 1024.0 * 1024.0);
    m_ramUsed = double(Common::usedRamBytes()) / (1024.0 * 1024.0 * 1024.0);
}

void SensorMonitor::poll()
{
    readRam();
    QNetworkReply *r = m_net.get(QNetworkRequest(QUrl("http://127.0.0.1:8085/data.json")));
    r->setParent(this);
    connect(r, &QNetworkReply::finished, this, [this, r] {
        r->deleteLater();
        if (r->error() == QNetworkReply::NoError) {
            m_failures = 0;
            parse(r->readAll());
        } else {
            ++m_failures;
            if (m_failures >= 2)
                m_available = false;
            emit updated();   // Arbeitsspeicher wird auch ohne Sensor-Programm aktualisiert
        }
    });
}

void SensorMonitor::parse(const QByteArray &json)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    if (root.isEmpty())
        return;
    Acc acc;
    walk(root, acc, QString(), -1, QString());
    m_available = acc.sawCpu || !acc.gpus.isEmpty();
    m_cpuTemp = acc.cpuTemp > 0 ? acc.cpuTemp : acc.cpuTempFallback;
    m_cpuClock = acc.cpuClock;
    m_cpuPower = acc.cpuPower;
    m_cpuLoad = acc.cpuLoad;
    m_gpus.clear();
    for (const GpuAcc &g : acc.gpus) {
        QVariantMap m;
        m["name"] = g.name;
        m["temp"] = g.temp;
        m["load"] = g.load;
        m["clock"] = g.clock;
        m["power"] = g.power;
        m["vramUsedMb"] = g.vramUsed;
        m_gpus << m;
    }
    {
        QMutexLocker l(&m_mutex);
        m_snap.maxCpuTemp = qMax(m_snap.maxCpuTemp, m_cpuTemp);
        m_snap.maxCpuPower = qMax(m_snap.maxCpuPower, m_cpuPower);
        if (m_cpuClock > 0 && (m_snap.minCpuClock == 0 || m_cpuClock < m_snap.minCpuClock))
            m_snap.minCpuClock = m_cpuClock;
        while (m_snap.maxGpuTemp.size() < acc.gpus.size())
            m_snap.maxGpuTemp << 0.0;
        for (int i = 0; i < acc.gpus.size(); ++i)
            m_snap.maxGpuTemp[i] = qMax(m_snap.maxGpuTemp[i], acc.gpus[i].temp);
    }
    m_history << m_cpuTemp;
    while (m_history.size() > 120)
        m_history.removeFirst();
    emit sample("cpu_temp", m_cpuTemp);
    for (int i = 0; i < acc.gpus.size(); ++i)
        emit sample(QString("gpu%1_temp").arg(i + 1), acc.gpus[i].temp);
    emit updated();
}
