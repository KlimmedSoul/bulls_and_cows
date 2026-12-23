// Общий объект звука для QML. Проверяет, включён ли звук, и передаёт нужный WAV в AplayProcess.

pragma Singleton
import QtQuick
import bulls_and_cows

QtObject {
    id: kit
    property bool soundOn: true
    property string soundsDir: ""

    // Запрашивает WAV короткого нажатия.
    function playClick() { play("click.wav") }
    // Запрашивает WAV победы.
    function playWin() { play("win.wav") }
    // Запрашивает WAV поражения.
    function playLose() { play("lose.wav") }
    // Запрашивает WAV открытия достижения.
    function playAchievement() { play("achievement.wav") }

    // При включённом звуке передаёт путь к подготовленному файлу общему проигрывателю.
    function play(file) {
        if (!kit.soundOn || kit.soundsDir === "")
            return
        player.playDetached(kit.soundsDir + "/" + file)
    }

    readonly property AplayProcess player: AplayProcess {}
}
