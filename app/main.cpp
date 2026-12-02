#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.loadFromModule("bulls_and_cows", "Main");
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
