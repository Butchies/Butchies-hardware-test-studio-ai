#include "aianalyzer.h"
#include "benchmarkcontroller.h"
#include "database.h"
#include "gpuscenerunner.h"
#include "hardwareinfo.h"
#include "logcontroller.h"
#include "sensormonitor.h"
#include "appsettings.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSurfaceFormat>
#include <QTimer>
#include <functional>
#include <memory>
#include <QDebug>

// 3D-Test-Kindprozess: wird vom Hauptprogramm pro Grafikkarte gestartet.
static int runGpuChild(int argc, char **argv, const QStringList &args)
{
    auto value = [&](const QString &key, const QString &def) {
        const int i = args.indexOf(key);
        return (i >= 0 && i + 1 < args.size()) ? args[i + 1] : def;
    };
    const int scene = value("--gpu-scene", "1").toInt();
    const int seconds = value("--seconds", "20").toInt();
    const QString adapter = value("--adapter", "0");
    const QString out = value("--out", "gpu.json");

    qputenv("QT_D3D_ADAPTER_INDEX", adapter.toUtf8());
#ifdef Q_OS_WIN
    qputenv("QSG_RHI_BACKEND", "d3d11");
#endif
    QSurfaceFormat fmt;
    fmt.setSwapInterval(0);   // ohne Bildsynchronisierung, damit die volle Leistung gemessen wird
    QSurfaceFormat::setDefaultFormat(fmt);

    QGuiApplication app(argc, argv);
    GpuSceneRunner runner(scene, seconds, out);
    QQmlApplicationEngine engine;
    engine.addImportPath(":/");
    engine.rootContext()->setContextProperty("scene", &runner);
    engine.load(QUrl("qrc:/HTS/qml/GpuScene.qml"));
    if (engine.rootObjects().isEmpty())
        return 3;
    return app.exec();
}

int main(int argc, char *argv[])
{
    QStringList args;
    for (int i = 0; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);
    if (args.contains("--gpu-scene"))
        return runGpuChild(argc, argv, args);

    QGuiApplication app(argc, argv);
    app.setOrganizationName("Butchies");
    app.setApplicationName("Hardware Test Studio AI");
    QQuickStyle::setStyle("Basic");

    Database db;
    db.open();
    HardwareInfo hw;
    hw.refresh();
    SensorMonitor sensors;
    sensors.start();
    AiAnalyzer ai(&db);
    BenchmarkController bench(&db, &hw, &sensors, &ai);
    LogController logs(&db, &ai);
    AppSettings settings;

    QQmlApplicationEngine engine;
    engine.addImportPath(":/");
    engine.addImportPath("qrc:/");
    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty("db", &db);
    ctx->setContextProperty("hw", &hw);
    ctx->setContextProperty("sensors", &sensors);
    ctx->setContextProperty("ai", &ai);
    ctx->setContextProperty("bench", &bench);
    ctx->setContextProperty("logs", &logs);
    ctx->setContextProperty("appSettings", &settings);
    engine.load(QUrl("qrc:/HTS/qml/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    // Entwicklertest (nur mit Umgebungsvariable HTS_SELFTEST): Seiten durchschalten und Tests durchlaufen lassen
    if (qEnvironmentVariableIsSet("HTS_SELFTEST")) {
        QObject *menu = engine.rootObjects().first()->findChild<QObject *>("menu");
        auto *step = new int(0);
        auto *t = new QTimer(&app);
        t->setInterval(600);
        QObject::connect(t, &QTimer::timeout, &app, [&, menu, step, t] {
            if (*step < 8) {
                QMetaObject::invokeMethod(menu, "selected", Q_ARG(int, *step));
                ++*step;
            } else if (*step == 8) {
                t->stop();
                const QStringList modes = qEnvironmentVariable("HTS_SELFTEST").split(',');
                auto *idx = new int(0);
                auto next = std::make_shared<std::function<void()>>();
                *next = [&, modes, idx, next] {
                    if (*idx >= modes.size()) {
                        for (const QVariant &r : db.runs(10)) {
                            const QVariantMap m = r.toMap();
                            qInfo().noquote() << "LAUF" << m["id"].toString() << m["kind"].toString() << m["verdict"].toString()
                                              << m["n_results"].toString() << "Werte";
                            for (const QVariant &x : db.results(m["id"].toLongLong())) {
                                const QVariantMap y = x.toMap();
                                qInfo().noquote() << "   " << y["device"].toString() << "|" << y["test"].toString() << "|"
                                                  << y["value"].toDouble() << y["unit"].toString() << "|" << y["status"].toString()
                                                  << "|" << y["detail"].toString();
                            }
                            qInfo().noquote() << m["summary"].toString();
                        }
                        app.quit();
                        return;
                    }
                    const QString mode = modes[(*idx)++];
                    qInfo().noquote() << "START" << mode;
                    QObject::connect(&bench, &BenchmarkController::finished, &app, [next] { (*next)(); },
                                     Qt::SingleShotConnection);
                    bench.start(mode, 1);
                };
                (*next)();
            }
        });
        t->start();
    }
    return app.exec();
}
