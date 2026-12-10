#include "common.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QThread>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace Common {

quint64 totalRamBytes()
{
#ifdef Q_OS_WIN
    MEMORYSTATUSEX m;
    m.dwLength = sizeof(m);
    GlobalMemoryStatusEx(&m);
    return m.ullTotalPhys;
#else
    return quint64(sysconf(_SC_PHYS_PAGES)) * quint64(sysconf(_SC_PAGE_SIZE));
#endif
}

quint64 usedRamBytes()
{
#ifdef Q_OS_WIN
    MEMORYSTATUSEX m;
    m.dwLength = sizeof(m);
    GlobalMemoryStatusEx(&m);
    return m.ullTotalPhys - m.ullAvailPhys;
#else
    QFile f("/proc/meminfo");
    quint64 total = 0, avail = 0;
    if (f.open(QIODevice::ReadOnly)) {
        while (!f.atEnd()) {
            const QByteArray l = f.readLine();
            if (l.startsWith("MemTotal:"))
                total = l.split(' ').at(l.split(' ').size() - 2).toULongLong() * 1024;
            else if (l.startsWith("MemAvailable:"))
                avail = l.split(' ').at(l.split(' ').size() - 2).toULongLong() * 1024;
        }
    }
    return total > avail ? total - avail : 0;
#endif
}

QString toolsDir()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath("tools");
}

QString dataDir()
{
    QString d = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                + "/ButchiesHardwareTestStudio";
    QDir().mkpath(d);
    return d;
}

QString nowIso()
{
    return QDateTime::currentDateTime().toString(Qt::ISODate);
}

int runProcess(const QString &program, const QStringList &args, QString *out, int timeoutMs,
               std::atomic_bool *cancel)
{
    QProcess p;
    p.setProcessChannelMode(QProcess::MergedChannels);
    p.start(program, args);
    if (!p.waitForStarted(5000))
        return -1;
    QElapsedTimer t;
    t.start();
    while (!p.waitForFinished(200)) {
        if (cancel && cancel->load()) {
            p.kill();
            p.waitForFinished(2000);
            return -3;
        }
        if (t.elapsed() > timeoutMs) {
            p.kill();
            p.waitForFinished(2000);
            return -2;
        }
    }
    if (out)
        *out = QString::fromUtf8(p.readAll());
    return p.exitCode();
}

int runPowerShell(const QString &script, QString *out, int timeoutMs, std::atomic_bool *cancel)
{
#ifdef Q_OS_WIN
    const QString full = "[Console]::OutputEncoding=[System.Text.Encoding]::UTF8;" + script;
    const QByteArray raw(reinterpret_cast<const char *>(full.utf16()), full.size() * 2);
    return runProcess("powershell.exe",
                      { "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass",
                        "-EncodedCommand", QString::fromLatin1(raw.toBase64()) },
                      out, timeoutMs, cancel);
#else
    Q_UNUSED(script) Q_UNUSED(out) Q_UNUSED(timeoutMs) Q_UNUSED(cancel)
    return -1;
#endif
}

} // namespace Common
