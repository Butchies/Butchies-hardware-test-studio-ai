#pragma once
#include <QObject>
#include <QSettings>

// Einstellungen für das Overlay (bleiben nach dem Neustart erhalten)
class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool overlayEnabled READ overlayEnabled WRITE setOverlayEnabled NOTIFY changed)
    Q_PROPERTY(bool overlayClickThrough READ overlayClickThrough WRITE setOverlayClickThrough NOTIFY changed)
    Q_PROPERTY(bool driverAutoUpdate READ driverAutoUpdate WRITE setDriverAutoUpdate NOTIFY changed)
    Q_PROPERTY(int overlayX READ overlayX WRITE setOverlayX NOTIFY changed)
    Q_PROPERTY(int overlayY READ overlayY WRITE setOverlayY NOTIFY changed)
public:
    using QObject::QObject;
    bool overlayEnabled() const { return QSettings().value("overlay/enabled", true).toBool(); }
    bool overlayClickThrough() const { return QSettings().value("overlay/clickThrough", false).toBool(); }
    bool driverAutoUpdate() const { return QSettings().value("drivers/auto", true).toBool(); }
    void setDriverAutoUpdate(bool v) { set("drivers/auto", v); }
    int overlayX() const { return QSettings().value("overlay/x", 24).toInt(); }
    int overlayY() const { return QSettings().value("overlay/y", 24).toInt(); }
    void setOverlayEnabled(bool v) { set("overlay/enabled", v); }
    void setOverlayClickThrough(bool v) { set("overlay/clickThrough", v); }
    void setOverlayX(int v) { set("overlay/x", v); }
    void setOverlayY(int v) { set("overlay/y", v); }
signals:
    void changed();
private:
    void set(const char *key, const QVariant &v)
    {
        if (QSettings().value(key) == v)
            return;
        QSettings().setValue(key, v);
        emit changed();
    }
};
