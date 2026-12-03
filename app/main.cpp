#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "gamebridge.hpp"

namespace {
// aplay — внешний процесс и qrc не читает: звуки модуля один раз распаковываются
// во temp, путь к каталогу уходит в QML (пустая строка — звук молчит).
QString unpackSounds()
{
  const QString dir = QDir::tempPath() + QStringLiteral("/bulls_and_cows-sounds");
  if (!QDir().mkpath(dir))
    return {};
  for (const char *name : {"click", "win", "lose", "achievement"}) {
    QFile in(QStringLiteral(":/qt/qml/bulls_and_cows/qml/assets/sounds/%1.wav")
                 .arg(QLatin1String(name)));
    if (!in.open(QIODevice::ReadOnly))
      return {};
    const QByteArray wav = in.readAll();
    QFile out(dir + QLatin1Char('/') + QLatin1String(name) + QStringLiteral(".wav"));
    if (!out.open(QIODevice::WriteOnly) || out.write(wav) != wav.size())
      return {};
  }
  return dir;
}
} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material");

    GameBridge bridge;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("bridge", &bridge);
    engine.rootContext()->setContextProperty("soundsDir", unpackSounds());
    engine.loadFromModule("bulls_and_cows", "Main");
    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    return app.exec();
}
