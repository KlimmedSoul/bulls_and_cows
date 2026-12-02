#include <cstdlib>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "gamebridge.hpp"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material");

    GameBridge bridge;
    // Служебная прокрутка без задержек для автотестов (в UI не открывается).
    if (qEnvironmentVariableIsSet("BC_AI_TURBO"))
        bridge.setSpeed(GameBridge::Turbo);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("bridge", &bridge);
    engine.loadFromModule("bulls_and_cows", "Main");
    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    return app.exec();
}
