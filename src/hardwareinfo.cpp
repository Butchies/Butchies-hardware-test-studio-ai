#include "hardwareinfo.h"
#include "common.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QThread>
#include <thread>

#ifdef Q_OS_WIN
#include <dxgi.h>
#endif

HardwareInfo::HardwareInfo(QObject *parent) : QObject(parent) {}

HardwareInfo::~HardwareInfo()
{
    if (m_thread) {
        m_thread->join();
        delete m_thread;
    }
}

static QVariantList detectGpus()
{
    QVariantList list;
#ifdef Q_OS_WIN
    IDXGIFactory1 *factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void **>(&factory)))) {
        IDXGIAdapter1 *a = nullptr;
        for (UINT i = 0; factory->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; ++i) {
            DXGI_ADAPTER_DESC1 d;
            a->GetDesc1(&d);
            if (!(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
                QVariantMap m;
                m["index"] = int(i);   // gleiche Nummer wie QT_D3D_ADAPTER_INDEX
                m["name"] = QString::fromWCharArray(d.Description);
                m["vramGb"] = double(d.DedicatedVideoMemory) / (1024.0 * 1024.0 * 1024.0);
                list << m;
            }
            a->Release();
        }
        factory->Release();
    }
#else
    // Entwicklungsumgebung ohne DXGI: ein Platzhalter, damit die Oberfläche testbar bleibt
    QVariantMap m;
    m["index"] = 0;
    m["name"] = "Test-Grafikadapter (nur Entwicklung)";
    m["vramGb"] = 0.0;
    list << m;
#endif
    return list;
}

void HardwareInfo::refresh()
{
    if (m_thread) {
        m_thread->join();
        delete m_thread;
    }
    m_thread = new std::thread([this] {
        QString cpu = "Unbekannter Prozessor";
        int threads = int(QThread::idealThreadCount());
        QVariantList disks;
#ifdef Q_OS_WIN
        QString out;
        const QString ps =
            "$c=Get-CimInstance Win32_Processor | Select-Object -First 1;"
            "$d=@(Get-CimInstance Win32_DiskDrive | ForEach-Object { [pscustomobject]@{n=$_.Model; s=[math]::Round($_.Size/1GB)} });"
            "[pscustomobject]@{cpu=$c.Name.Trim(); threads=$c.NumberOfLogicalProcessors; disks=$d} | ConvertTo-Json -Compress -Depth 4";
        if (Common::runPowerShell(ps, &out, 30000) == 0) {
            const QJsonObject o = QJsonDocument::fromJson(out.trimmed().toUtf8()).object();
            if (o.contains("cpu"))
                cpu = o["cpu"].toString();
            if (o["threads"].toInt() > 0)
                threads = o["threads"].toInt();
            const QJsonValue dv = o["disks"];
            const QJsonArray arr = dv.isArray() ? dv.toArray() : QJsonArray{ dv };
            for (const QJsonValue &v : arr) {
                const QJsonObject d = v.toObject();
                if (!d.isEmpty())
                    disks << QString("%1 (%2 GB)").arg(d["n"].toString()).arg(d["s"].toInt());
            }
        }
#else
        QFile f("/proc/cpuinfo");
        if (f.open(QIODevice::ReadOnly)) {
            for (const QByteArray &l : f.readAll().split('\n'))
                if (l.startsWith("model name")) {
                    cpu = QString::fromUtf8(l.mid(l.indexOf(':') + 1)).trimmed();
                    break;
                }
        }
#endif
        QMetaObject::invokeMethod(this, [this, cpu, threads, disks] { apply(cpu, threads, disks); },
                                  Qt::QueuedConnection);
    });
}

void HardwareInfo::apply(const QString &cpu, int threads, const QVariantList &disks)
{
    m_cpu = cpu;
    m_threads = threads;
    m_disks = disks;
    m_gpus = detectGpus();
    m_ramGb = double(Common::totalRamBytes()) / (1024.0 * 1024.0 * 1024.0);
    m_ready = true;
    emit changed();
}

QString HardwareInfo::toJson() const
{
    QJsonObject o;
    o["cpu"] = m_cpu;
    o["threads"] = m_threads;
    o["ramGb"] = m_ramGb;
    o["gpus"] = QJsonArray::fromVariantList(m_gpus);
    o["disks"] = QJsonArray::fromVariantList(m_disks);
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}
