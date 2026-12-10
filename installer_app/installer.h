#pragma once
#include <QObject>
#include <QProcess>
#include <QString>

// Installations- und Deinstallationslogik des animierten Installers.
// Die Nutzdaten (ZIP) hängen hinten an der Setup-Datei: [exe][zip][Größe 8 Byte][Kennung "HTSPAYL1"].
class Installer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString installDir READ installDir WRITE setInstallDir NOTIFY changed)
    Q_PROPERTY(bool desktopShortcut READ desktopShortcut WRITE setDesktopShortcut NOTIFY changed)
    Q_PROPERTY(bool uninstallMode READ uninstallMode CONSTANT)
    Q_PROPERTY(bool payloadFound READ payloadFound CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString status READ status NOTIFY progressChanged)
public:
    explicit Installer(bool uninstall, QObject *parent = nullptr);

    QString installDir() const { return m_dir; }
    void setInstallDir(const QString &d);
    bool desktopShortcut() const { return m_desktop; }
    void setDesktopShortcut(bool v);
    bool uninstallMode() const { return m_uninstall; }
    bool payloadFound() const { return m_payloadOffset >= 0; }
    QString version() const;
    double progress() const { return m_progress; }
    QString status() const { return m_status; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void launchApp();
    Q_INVOKABLE bool dirLooksValid(const QString &d) const;

    static QString parseProgressLine(const QByteArray &line, double *fraction);   // für Tests

signals:
    void changed();
    void progressChanged();
    void finished(bool ok, const QString &message);

private:
    void setProgress(double p, const QString &s);
    void extract();
    void shortcuts();
    void registerApp();
    void uninstall();
    void fail(const QString &msg);
    void runScript(const QString &script, std::function<void(bool)> done, double from, double to,
                   const QString &status);
    QString startMenuDir() const;
    QString desktopLink() const;

    bool m_uninstall;
    bool m_desktop = true;
    QString m_dir;
    qint64 m_payloadOffset = -1;
    qint64 m_payloadSize = 0;
    double m_progress = 0;
    QString m_status;
    QString m_zipPath;
    QString m_sourceFile;
    QProcess *m_proc = nullptr;
};
