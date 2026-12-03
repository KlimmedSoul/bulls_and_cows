#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "gamebridge.hpp"
#include "sounds.hpp"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material");

    GameBridge bridge;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("bridge", &bridge);
    // aplay — внешний процесс и qrc не читает: scaled-под текущую громкость
    // звуки уходят во temp (см. sounds.hpp), путь — в QML (пусто — тишина).
    engine.rootContext()->setContextProperty("soundsDir",
                                            sounds::scaledDir(bridge.volume()));
    engine.loadFromModule("bulls_and_cows", "Main");
    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    return app.exec();
}
