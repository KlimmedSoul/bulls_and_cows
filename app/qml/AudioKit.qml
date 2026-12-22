// Общий объект звука для QML. Проверяет, включён ли звук, и передаёт нужный WAV в AplayProcess.

pragma Singleton
import QtQuick
import bulls_and_cows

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

    property Component player: Component {
        AplayProcess {
            required property string file
            Component.onCompleted: playDetached(file)
        }
    }
}
