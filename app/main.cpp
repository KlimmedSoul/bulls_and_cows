/* 
    Точка входа. Здесь создаются Qt-приложение, мост к C++ и движок QML.
    
    Архитектура
    1. src/core хранит правила и данные игры на C++17. Этот слой можно собрать отдельно.
    2. GameBridge принимает команды из QML, вызывает ядро и хранит состояние текущей партии.
    Свойства и сигналы моста сообщают экранам о результате, истории и смене фазы.
    3. Main.qml управляет переходами. Остальные QML-файлы рисуют экраны и собирают ввод.
    4. StatsStore читает и записывает прогресс и настройки. Звук обслуживают sounds и AudioKit.

    Например, кнопка «Проверка» в одиночном режиме вызывает bridge.submitGuess().
    Мост вызывает bc::attempt(), ядро считает быков и коров и добавляет попытку в историю.
    GamePage обновляет список по historyChanged. При завершении мост записывает итог партии.
*/

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "gamebridge.hpp"
#include "sounds.hpp"

// Готовит Qt, ставит стиль Material, регистрирует общие объекты для QML.
// После загрузки окна app.exec() запускает цикл событий и возвращает код выхода.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material");

    // Мост загружает сохранение при создании и живёт всё время работы интерфейса.
    GameBridge bridge;

    QQmlApplicationEngine engine;
    // Свойства контекста доступны страницам QML через имена bridge и soundsDir.
    engine.rootContext()->setContextProperty("bridge", &bridge);
    engine.rootContext()->setContextProperty("soundsDir", sounds::scaledDir(bridge.volume()));

    // Имя модуля задано в app/CMakeLists.txt. Main открывает главное окно.
    engine.loadFromModule("bulls_and_cows", "Main");
    
    // Пустой список означает, что движок не смог создать корневой объект. Завершаем запуск с ошибкой.
    if (engine.rootObjects().isEmpty()) return EXIT_FAILURE;

    return app.exec();
}
