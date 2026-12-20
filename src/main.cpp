#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QtQml/qqml.h>

#include "aiclient.h"
#include "appsettings.h"
#include "scenemodel.h"
#include "ttsclient.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("SceneNarrator"));
    QGuiApplication::setApplicationName(QStringLiteral("SceneNarrator"));

    qmlRegisterType<AppSettings>("SceneNarrator.Core", 1, 0, "AppSettings");
    qmlRegisterType<SceneModel>("SceneNarrator.Core", 1, 0, "SceneModel");
    qmlRegisterType<AiClient>("SceneNarrator.Core", 1, 0, "AiClient");
    qmlRegisterType<TtsClient>("SceneNarrator.Core", 1, 0, "TtsClient");

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/SceneNarrator/qml/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    // Smoke test / README screenshots: `scene-narrator --screenshot out.png [delayMs]`
    const QStringList args = app.arguments();
    const qsizetype i = args.indexOf(QStringLiteral("--screenshot"));
    if (i > 0 && i + 1 < args.size()) {
        const int delay = i + 2 < args.size() ? args.at(i + 2).toInt() : 1500;
        QTimer::singleShot(delay, &app, [&engine, path = args.at(i + 1)] {
            auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
            const bool ok = window && window->grabWindow().save(path);
            QCoreApplication::exit(ok ? 0 : 2);
        });
    }
    return app.exec();
}
