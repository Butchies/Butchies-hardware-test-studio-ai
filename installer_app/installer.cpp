#include "installer.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <functional>

static const char kMagic[] = "HTSPAYL1";
static const char kAppExe[] = "HardwareTestStudio.exe";
static const char kAppName[] = "Butchies Hardware Test Studio AI";
static const char kRegKey[] = "HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ButchiesHardwareTestStudioAI";

static QString psQuote(const QString &s)
{
    QString t = s;
    t.replace("'", "''");
    return "'" + t + "'";
}

Installer::Installer(bool uninstall, QObject *parent) : QObject(parent), m_uninstall(uninstall)
{
    QString base = qEnvironmentVariable("ProgramFiles");
    if (base.isEmpty())
        base = QDir::homePath();
    m_dir = QDir::toNativeSeparators(base + "/" + kAppName);
    if (m_uninstall) {
        // Die Deinstallation liegt im Unterordner "Deinstallation" des Programmordners
        QDir d(QCoreApplication::applicationDirPath());
        d.cdUp();
        m_dir = QDir::toNativeSeparators(d.absolutePath());
        return;
    }
    // Nutzdaten hinten an der Setup-Datei suchen (--source <Datei>, sonst die eigene Datei)
    m_sourceFile = QCoreApplication::applicationFilePath();
    const QStringList args = QCoreApplication::arguments();
    const int si = args.indexOf("--source");
    if (si >= 0 && si + 1 < args.size())
        m_sourceFile = args.at(si + 1);
    QFile self(m_sourceFile);
    if (self.open(QIODevice::ReadOnly) && self.size() > 16) {
        self.seek(self.size() - 16);
        const QByteArray tail = self.read(16);
        if (tail.mid(8) == QByteArray(kMagic, 8)) {
            quint64 sz = 0;
            memcpy(&sz, tail.constData(), 8);
            if (qint64(sz) > 0 && qint64(sz) < self.size() - 16) {
                m_payloadSize = qint64(sz);
                m_payloadOffset = self.size() - 16 - m_payloadSize;
            }
        }
    }
    if (m_payloadOffset < 0) {   // Entwicklungshilfe: payload.zip neben der Setup-Datei
        const QString z = QCoreApplication::applicationDirPath() + "/payload.zip";
        if (QFile::exists(z)) {
            m_zipPath = z;
            m_payloadOffset = 0;
        }
    }
}

QString Installer::version() const
{
    return qEnvironmentVariable("HTS_VERSION", "1.0");
}

void Installer::setInstallDir(const QString &d)
{
    if (d == m_dir)
        return;
    m_dir = d;
    emit changed();
}

void Installer::setDesktopShortcut(bool v)
{
    if (v == m_desktop)
        return;
    m_desktop = v;
    emit changed();
}

bool Installer::dirLooksValid(const QString &d) const
{
    const QString t = d.trimmed();
    return t.size() >= 4 && QDir::isAbsolutePath(t) && !t.contains('"');
}

QString Installer::startMenuDir() const
{
    QString pd = qEnvironmentVariable("ProgramData");
    if (pd.isEmpty())
        pd = QDir::tempPath();
    return pd + "/Microsoft/Windows/Start Menu/Programs/" + kAppName;
}

QString Installer::desktopLink() const
{
    QString pub = qEnvironmentVariable("PUBLIC");
    if (pub.isEmpty())
        pub = QDir::homePath();
    return pub + "/Desktop/" + kAppName + ".lnk";
}

void Installer::setProgress(double p, const QString &s)
{
    m_progress = qBound(0.0, p, 1.0);
    if (!s.isEmpty())
        m_status = s;
    emit progressChanged();
}

void Installer::fail(const QString &msg)
{
    emit finished(false, msg);
}

QString Installer::parseProgressLine(const QByteArray &line, double *fraction)
{
    // Zeilenformat: "P <fertig> <gesamt>"
    const QList<QByteArray> p = line.trimmed().split(' ');
    if (p.size() == 3 && p[0] == "P") {
        const double d = p[1].toDouble(), t = p[2].toDouble();
        if (t > 0 && fraction)
            *fraction = d / t;
        return QString::fromLatin1(line.trimmed());
    }
    return QString();
}

void Installer::runScript(const QString &script, std::function<void(bool)> done, double from, double to,
                          const QString &status)
{
    setProgress(from, status);
    m_proc = new QProcess(this);
    m_proc->setProcessChannelMode(QProcess::MergedChannels);
    auto *buf = new QByteArray;
    connect(m_proc, &QProcess::readyRead, this, [this, buf, from, to] {
        buf->append(m_proc->readAll());
        int nl;
        while ((nl = buf->indexOf('\n')) >= 0) {
            const QByteArray line = buf->left(nl);
            buf->remove(0, nl + 1);
            double f = 0;
            if (!parseProgressLine(line, &f).isEmpty())
                setProgress(from + (to - from) * f, QString());
        }
    });
    connect(m_proc, &QProcess::finished, this, [this, done, to, buf](int code, QProcess::ExitStatus st) {
        delete buf;
        m_proc->deleteLater();
        m_proc = nullptr;
        setProgress(to, QString());
        done(code == 0 && st == QProcess::NormalExit);
    });
#ifdef Q_OS_WIN
    const QByteArray raw(reinterpret_cast<const char *>(script.utf16()), script.size() * 2);
    m_proc->start("powershell.exe", { "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass",
                                      "-EncodedCommand", QString::fromLatin1(raw.toBase64()) });
#else
    m_proc->start("python3", { "-c", script });   // nur für Tests unter Linux
#endif
}

void Installer::start()
{
    if (m_uninstall) {
        uninstall();
        return;
    }
    if (!payloadFound()) {
        fail("Die Programmdaten fehlen in dieser Setup-Datei. Bitte lade den Installer erneut herunter.");
        return;
    }
    if (!dirLooksValid(m_dir)) {
        fail("Der Zielordner ist ungültig.");
        return;
    }
    // Nutzdaten in eine temporäre Datei schreiben
    setProgress(0.01, "Dateien werden vorbereitet …");
    if (m_zipPath.isEmpty()) {
        m_zipPath = QDir::tempPath() + "/hts_payload.zip";
        QFile in(m_sourceFile), out(m_zipPath);
        if (!in.open(QIODevice::ReadOnly) || !out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            fail("Die Dateien konnten nicht vorbereitet werden (Schreibrechte im temporären Ordner?).");
            return;
        }
        in.seek(m_payloadOffset);
        qint64 left = m_payloadSize;
        while (left > 0) {
            const QByteArray b = in.read(qMin<qint64>(left, 4 << 20));
            if (b.isEmpty()) {
                fail("Die Setup-Datei ist beschädigt.");
                return;
            }
            out.write(b);
            left -= b.size();
        }
    }
    QDir().mkpath(m_dir);
    extract();
}

void Installer::extract()
{
    const QString un = m_dir + "/Deinstallation";
#ifdef Q_OS_WIN
    const QString script = QString(
        "$ErrorActionPreference='Stop'\n"
        "Add-Type -AssemblyName System.IO.Compression.FileSystem\n"
        "$zip=%1; $app=%2; $ui=%3\n"
        "$z=[IO.Compression.ZipFile]::OpenRead($zip)\n"
        "$list=@($z.Entries | Where-Object { $_.FullName -like 'app/*' -or $_.FullName -like 'ui/*' }); $n=$list.Count; $i=0\n"
        "foreach($e in $list){\n"
        " if($e.FullName -like 'app/*'){ $t=Join-Path $app $e.FullName.Substring(4) } else { $t=Join-Path $ui $e.FullName.Substring(3) }\n"
        " if($e.FullName.EndsWith('/')){ New-Item -ItemType Directory -Force $t | Out-Null }\n"
        " else { New-Item -ItemType Directory -Force (Split-Path $t) | Out-Null; [IO.Compression.ZipFileExtensions]::ExtractToFile($e,$t,$true) }\n"
        " $i++; Write-Output \"P $i $n\" }\n"
        "$z.Dispose()\n").arg(psQuote(QDir::toNativeSeparators(m_zipPath)), psQuote(QDir::toNativeSeparators(m_dir)),
                              psQuote(QDir::toNativeSeparators(un)));
#else
    const QString script = QString(
        "import zipfile,os\n"
        "z=zipfile.ZipFile('%1'); app='%2'; ui='%3'\n"
        "ms=[m for m in z.namelist() if m.startswith('app/') or m.startswith('ui/')]; n=len(ms)\n"
        "for i,m in enumerate(ms,1):\n"
        "    t=os.path.join(app,m[4:]) if m.startswith('app/') else os.path.join(ui,m[3:])\n"
        "    if m.endswith('/'): os.makedirs(t,exist_ok=True)\n"
        "    else:\n"
        "        os.makedirs(os.path.dirname(t),exist_ok=True); open(t,'wb').write(z.read(m))\n"
        "    print('P',i,n,flush=True)\n").arg(m_zipPath, m_dir, un);
#endif
    runScript(script, [this](bool ok) {
        QFile::remove(m_zipPath);
        if (!ok) {
            fail("Das Entpacken ist fehlgeschlagen. Ist genug Speicherplatz frei und läuft das Setup als Administrator?");
            return;
        }
        QTimer::singleShot(250, this, [this] { shortcuts(); });
    }, 0.05, 0.80, "Programmdateien werden installiert …");
}

void Installer::shortcuts()
{
#ifdef Q_OS_WIN
    QString script = QString(
        "$ErrorActionPreference='Stop'\n"
        "$sh=New-Object -ComObject WScript.Shell\n"
        "$exe=%1; $wd=%2\n"
        "New-Item -ItemType Directory -Force %3 | Out-Null\n"
        "$l=$sh.CreateShortcut((Join-Path %3 '%4.lnk')); $l.TargetPath=$exe; $l.WorkingDirectory=$wd; $l.Save()\n")
        .arg(psQuote(QDir::toNativeSeparators(m_dir + "/" + kAppExe)), psQuote(QDir::toNativeSeparators(m_dir)),
             psQuote(QDir::toNativeSeparators(startMenuDir())), kAppName);
    if (m_desktop)
        script += QString("$d=$sh.CreateShortcut(%1); $d.TargetPath=$exe; $d.WorkingDirectory=$wd; $d.Save()\n")
                      .arg(psQuote(QDir::toNativeSeparators(desktopLink())));
    runScript(script, [this](bool) { QTimer::singleShot(250, this, [this] { registerApp(); }); },
              0.80, 0.92, "Verknüpfungen werden angelegt …");
#else
    setProgress(0.92, "Verknüpfungen werden angelegt …");
    QTimer::singleShot(250, this, [this] { registerApp(); });
#endif
}

void Installer::registerApp()
{
    setProgress(0.94, "Deinstallation wird eingerichtet …");
    const QString un = m_dir + "/Deinstallation/HtsSetup.exe";   // wurde beim Entpacken mitgeliefert
#ifdef Q_OS_WIN
    QSettings reg(kRegKey, QSettings::NativeFormat);
    reg.setValue("DisplayName", kAppName);
    reg.setValue("DisplayVersion", version());
    reg.setValue("Publisher", "Butchies");
    reg.setValue("InstallLocation", QDir::toNativeSeparators(m_dir));
    reg.setValue("DisplayIcon", QDir::toNativeSeparators(m_dir + "/" + kAppExe));
    reg.setValue("UninstallString", "\"" + QDir::toNativeSeparators(un) + "\" --deinstallieren");
    reg.setValue("NoModify", 1);
    reg.setValue("NoRepair", 1);
    reg.sync();
#endif
    QTimer::singleShot(350, this, [this] {
        setProgress(1.0, "Fertig");
        emit finished(true, QString());
    });
}

void Installer::uninstall()
{
    setProgress(0.05, "Verknüpfungen werden entfernt …");
    QTimer::singleShot(500, this, [this] {
        QFile::remove(desktopLink());
        QDir(startMenuDir()).removeRecursively();
        setProgress(0.40, "Einträge werden entfernt …");
        QTimer::singleShot(500, this, [this] {
#ifdef Q_OS_WIN
            QSettings(kRegKey, QSettings::NativeFormat).remove("");
#endif
            setProgress(0.70, "Programmdateien werden gelöscht …");
            QTimer::singleShot(500, this, [this] {
                // Eigene Datei läuft noch: Ordner nach dem Beenden löschen
                const QString d = QDir::toNativeSeparators(m_dir);
#ifdef Q_OS_WIN
                QProcess::startDetached("cmd.exe", { "/c", "ping 127.0.0.1 -n 3 >nul & rmdir /s /q \"" + d + "\"" });
#endif
                setProgress(1.0, "Fertig");
                emit finished(true, QString());
            });
        });
    });
}

void Installer::launchApp()
{
    QProcess::startDetached(m_dir + "/" + kAppExe, {}, m_dir);
}
