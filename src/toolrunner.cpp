#include "toolrunner.h"
#include "common.h"

#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QDirIterator>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTemporaryDir>

namespace ToolRunner {

Out sevenZipBenchmark(std::atomic_bool &cancel)
{
    Out r;
    const QString exe = QDir(Common::toolsDir()).filePath("7zip/7z.exe");
    if (!QFile::exists(exe)) {
        r.error = "7-Zip nicht gefunden (tools/7zip/7z.exe)";
        return r;
    }
    QString out;
    const int code = Common::runProcess(exe, { "b", "2" }, &out, 180000, &cancel);
    if (code != 0) {
        r.error = code == -3 ? "abgebrochen" : "7-Zip-Test fehlgeschlagen";
        return r;
    }
    // Letzte Zeile "Tot:" enthält die Gesamtwertung (MIPS) als letzte Zahl.
    static const QRegularExpression num("(\\d+)");
    for (const QString &line : out.split('\n')) {
        if (line.trimmed().startsWith("Tot:")) {
            const auto all = num.globalMatch(line);
            QString last;
            for (auto it = all; it.hasNext();)
                last = it.next().captured(1);
            r.value = last.toDouble();
            r.ok = r.value > 0;
            r.detail = line.simplified();
        }
    }
    if (!r.ok)
        r.error = "Ergebnis von 7-Zip nicht lesbar";
    return r;
}

Out diskBenchmark(const QString &drive, int seconds, std::atomic_bool &cancel)
{
    Out r;
    const QString exe = QDir(Common::toolsDir()).filePath("diskspd/diskspd.exe");
    if (!QFile::exists(exe)) {
        r.error = "DiskSpd nicht gefunden (tools/diskspd/diskspd.exe)";
        return r;
    }
    const QString file = drive + "hts_disktest.tmp";
    QString out;
    const int code = Common::runProcess(
        exe,
        { "-b1M", QString("-d%1").arg(seconds), "-o8", "-t4", "-Sh", "-w30", "-L", "-c2G", file },
        &out, (seconds + 120) * 1000, &cancel);
    QFile::remove(file);
    if (code != 0) {
        r.error = code == -3 ? "abgebrochen" : "DiskSpd fehlgeschlagen";
        return r;
    }
    // Erste "total:"-Zeile = Gesamt (Lesen+Schreiben). Spalten: Bytes | I/Os | MiB/s | IOPS | ...
    for (const QString &line : out.split('\n')) {
        if (line.trimmed().startsWith("total:")) {
            const QStringList cols = line.split('|');
            if (cols.size() >= 3) {
                r.value = cols[2].trimmed().toDouble();
                r.ok = r.value > 0;
                r.detail = QString("%1 IOPS").arg(cols.value(3).trimmed());
            }
            break;
        }
    }
    if (!r.ok)
        r.error = "Ergebnis von DiskSpd nicht lesbar";
    return r;
}

bool parseFurmarkOutput(const QString &text, double *avgFps, double *score)
{
    static const QRegularExpression avg1("(?:avg|average)[^\\n\\d]{0,24}fps[^\\d\\n]{0,12}(\\d+(?:[.,]\\d+)?)",
                                         QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression avg2("fps[^\\n\\d]{0,12}(?:avg|average)[^\\d\\n]{0,8}(\\d+(?:[.,]\\d+)?)",
                                         QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression any("(\\d+(?:[.,]\\d+)?)\\s*fps", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression sc("score[^\\d\\n]{0,12}(\\d+)", QRegularExpression::CaseInsensitiveOption);
    auto num = [](const QString &t) { return QString(t).replace(',', '.').toDouble(); };
    double fps = 0;
    QRegularExpressionMatch m = avg1.match(text);
    if (!m.hasMatch())
        m = avg2.match(text);
    if (m.hasMatch()) {
        fps = num(m.captured(1));
    } else {
        // Keine Durchschnittszeile: Mittelwert aller genannten Bildraten
        double sum = 0;
        int n = 0;
        for (auto it = any.globalMatch(text); it.hasNext();) {
            const double v = num(it.next().captured(1));
            if (v > 0) {
                sum += v;
                ++n;
            }
        }
        if (n > 0)
            fps = sum / n;
    }
    if (avgFps)
        *avgFps = fps;
    if (score) {
        const auto s = sc.match(text);
        *score = s.hasMatch() ? s.captured(1).toDouble() : 0;
    }
    return fps > 0;
}

Out furmarkBenchmark(int gpuIndex, int seconds, std::atomic_bool &cancel)
{
    Out r;
    const QString exe = QDir(Common::toolsDir()).filePath("furmark/furmark.exe");
    if (!QFile::exists(exe)) {
        r.error = "FurMark nicht enthalten (tools/furmark/furmark.exe)";
        return r;
    }
    // Verfügbare Demos abfragen: Vulkan bevorzugen, weil nur dort die Grafikkarte per Nummer wählbar ist
    QString list;
    Common::runProcess(exe, { "--demolist" }, &list, 20000, &cancel);
    static const QRegularExpression demoRe("\"(furmark-[a-z0-9\\-]+)\"");
    QStringList names;
    for (auto it = demoRe.globalMatch(list); it.hasNext();)
        names << it.next().captured(1);
    QString demo = "furmark-vk";
    if (!names.isEmpty() && !names.contains(demo))
        demo = names.contains("furmark-gl") ? "furmark-gl" : names.first();
    const bool vulkan = demo.endsWith("-vk");

    QTemporaryDir tmp;
    const QDateTime started = QDateTime::currentDateTime();
    QStringList args{ "--demo", demo, "--width", "1280", "--height", "720", "--msaa", "1", "--benchmark",
                      "--no-score-box", "--duration-ms", QString::number(seconds * 1000),
                      "--print-render-speed", "--export-dir", tmp.path() };
    if (vulkan)
        args << "--gpu-index" << QString::number(gpuIndex);
    QString out;
    const int code = Common::runProcess(exe, args, &out, (seconds + 90) * 1000, &cancel);
    if (code == -3) {
        r.error = "abgebrochen";
        return r;
    }
    if (code == -1 || code == -2) {
        r.error = code == -2 ? "FurMark wurde nicht rechtzeitig fertig" : "FurMark konnte nicht gestartet werden";
        return r;
    }
    double fps = 0, score = 0;
    bool ok = parseFurmarkOutput(out, &fps, &score);
    if (!ok) {
        // Ersatz: Ergebnisdateien suchen, die FurMark während des Laufs geschrieben hat
        for (const QString &dirPath : { tmp.path(), QFileInfo(exe).absolutePath() }) {
            QDirIterator it(dirPath, { "*.csv", "*.txt", "*.log" }, QDir::Files);
            while (it.hasNext() && !ok) {
                QFile f(it.next());
                if (QFileInfo(f).lastModified() < started.addSecs(-2) || !f.open(QIODevice::ReadOnly))
                    continue;
                ok = parseFurmarkOutput(QString::fromUtf8(f.read(2 << 20)), &fps, &score);
            }
            if (ok)
                break;
        }
    }
    r.detail = QString("Demo %1%2").arg(demo, vulkan ? QString(", Vulkan-Grafikkarte %1").arg(gpuIndex)
                                                      : QString(" (OpenGL: es wird die Standard-Grafikkarte genutzt)"));
    if (score > 0)
        r.detail += QString(", Punkte %1").arg(int(score));
    if (!ok) {
        r.error = "FurMark lief, aber die Bildrate war in der Ausgabe nicht zu finden";
        return r;
    }
    r.ok = true;
    r.value = fps;
    return r;
}

} // namespace ToolRunner
