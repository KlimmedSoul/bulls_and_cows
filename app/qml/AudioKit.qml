pragma Singleton
import QtQuick
import bulls_and_cows

// Звуковой слой без Qt Multimedia (конвенция «простой код»): каждое событие
// асинхронно запускает 'aplay -q' и не ждёт (fire-and-forget).
// soundsDir — звуки модуля, распакованные во temp scaled-под громкость из
// сейва (sounds.hpp; aplay не читает qrc и не знает громкости), путь задаёт
// Main.qml, ибо синглтон контекстные свойства не видит; пустой — тишина.
// soundOn — QML-свойство, как тема: без QSettings. Ошибки сессии (нет карты,
// aplay не установлен, занято) не обрабатываются: тишина — штатный случай.
QtObject {
    id: kit
    property bool soundOn: true
    property string soundsDir: ""

    function playClick() { play("click.wav") }
    function playWin() { play("win.wav") }
    function playLose() { play("lose.wav") }
    function playAchievement() { play("achievement.wav") }

    function play(file) {
        if (!kit.soundOn || kit.soundsDir === "")
            return
        player.createObject(kit, { file: kit.soundsDir + "/" + file })
    }

    // Процесс: запускает detached aplay и сразу себя уничтожает.
    property Component player: Component {
        AplayProcess {
            required property string file
            Component.onCompleted: playDetached(file)
        }
    }
}
