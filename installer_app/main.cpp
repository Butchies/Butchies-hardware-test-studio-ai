#include "installer.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTimer>
#include <QDebug>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("Butchies Hardware Test Studio AI Setup");
    QQuickStyle::setStyle("Basic");
    const bool un = app.arguments().contains("--deinstallieren");
    Installer inst(un);
    QQmlApplicationEngine engine;
    engine.addImportPath("qrc:/");
    engine.rootContext()->setContextProperty("inst", &inst);
    engine.load(QUrl("qrc:/HTSSetup/qml/Setup.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    if (qEnvironmentVariableIsSet("HTS_SETUP_AUTO")) {   // Entwicklertest ohne Mausklicks
        inst.setInstallDir(qEnvironmentVariable("HTS_SETUP_AUTO"));
        QObject::connect(&inst, &Installer::finished, &app, [&app](bool ok, const QString &m) {
            qInfo().noquote() << "FERTIG" << ok << m;
            app.quit();
        });
        QTimer::singleShot(1500, &inst, &Installer::start);
    }
    return app.exec();
}
