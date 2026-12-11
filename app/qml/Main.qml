import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    // 1280×720 (HD) — дефолтный пресет настроек; реальные размер и fullscreen
    // приходят из сейва в Component.onCompleted (без сейва — те же значения).
    width: 1280
    height: 720
    minimumWidth: 400
    visible: true
    title: win.devilish ? qsTr("Быки и Коровы 👹") : qsTr("Быки и коровы")

    // Home/Setup пушат экраны через окно (id в стеке виден только этому файлу).
    property alias stackView: stack

    // токены палитры «вечерний луг»: 02-design-tokens.md
    property bool dark: false
    // Дьявольский режим — пасхалка античита при подделанном сохранении
    // (bridge.tampered). Палитра devilish-palette.md; приоритет над dark/light,
    // при false «вечерний луг» не меняется.
    readonly property bool devilish: bridge.tampered
    // все числа в UI подменены на это (приёмка пасхалки)
    readonly property string doom: "66666666"
    /// Числа в текст: наружу — doom, иначе обычное значение.
    function num(n) { return devilish ? doom : String(n) }

    readonly property color bull:    devilish ? "#FF4A1C" : dark ? "#F0964B" : "#C2611E"
    readonly property color cow:     devilish ? "#C79A2B" : dark ? "#6BB6E8" : "#1D6FA5"
    readonly property color success: devilish ? "#C79A2B" : dark ? "#62C08A" : "#2F8F5B"
    readonly property color error:   devilish ? "#FF4A1C" : dark ? "#F07B6F" : "#B3392F"
    readonly property color sub:     devilish ? "#C79A2B" : dark ? "#98A2BC" : "#8B7D63"
    readonly property color card:    devilish ? "#2A0E12" : dark ? "#232E4A" : "#FFFCF3"
    readonly property color line:    devilish ? "#5A1A1F" : dark ? "#33405F" : "#E4D9C3"
    readonly property color ink:     devilish ? "#F2DCCB" : dark ? "#EAE6DA" : "#3B3122"
    readonly property color accent:  devilish ? "#FF4A1C" : dark ? "#6FBE8E" : "#3E7A50"
    readonly property url logo:      dark || devilish ? "assets/logo_dark.svg" : "assets/logo.svg"
    readonly property string mono: Qt.fontFamilies().includes("JetBrains Mono")
                                   ? "JetBrains Mono" : "monospace"

    // единственная точка темо-переключения: Material.* токены
    Material.theme: dark || devilish ? Material.Dark : Material.Light

    // путь к распакованным звукам — контекстное свойство, а синглтон их не
    // видит: прокидываем вручную (пустая строка — приложение молчит).
    Component.onCompleted: {
        AudioKit.soundsDir = soundsDir
        applyResolution()
        if (bridge.fullscreen)
            win.showFullScreen()
    }

    // Настройки из сейва применяем здесь: мост окно не видит (spec-pr-settings).
    function applyResolution() {
        const wh = bridge.resolution.split("x")
        win.width = parseInt(wh[0], 10)
        win.height = parseInt(wh[1], 10)
    }
    function applyFullscreen() {
        if (bridge.fullscreen) {
            win.showFullScreen()
        } else {
            win.showNormal()
            applyResolution()  // на выход из full-screen — назад к выбранному пресету
        }
    }
    Material.accent: win.accent
    Material.background: devilish ? "#1A0508" : dark ? "#182136" : "#F5EEDF"
    Material.foreground: win.ink

    header: ToolBar {
        Material.primary: win.devilish ? "#1A0508" : win.dark ? "#182136" : "#F5EEDF" // шапка = bg (02-токены)
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton {
                text: "←"
                font.pixelSize: 20
                // на SettingsPage — своя «Назад» (возврат туда, откуда позвали,
                // без reset идущей партии), глобальная кнопка не нужна
                visible: stack.depth > 1
                         && (!stack.currentItem
                             || stack.currentItem.objectName !== "SettingsPage")
                onClicked: {
                    // выход из идущей партии; reset сам по себе не «возврат на Home»
                    bridge.reset()
                    if (stack.depth > 1)
                        stack.pop(null)
                }
            }
            Label {
                text: qsTr("Быки и коровы")
                font.pixelSize: 18
                Layout.leftMargin: stack.depth > 1 ? 0 : 12
            }
            Item { Layout.fillWidth: true }
            ToolButton {
                objectName: "SettingsToggle"
                text: "⚙"
                font.pixelSize: 20
                visible: !stack.currentItem
                         || stack.currentItem.objectName !== "SettingsPage"
                onClicked: stack.push("SettingsPage.qml")
            }
            ToolButton {
                objectName: "SoundToggle"
                text: AudioKit.soundOn ? "🔊" : "⚪︎"
                font.pixelSize: 20
                onClicked: AudioKit.soundOn = !AudioKit.soundOn
            }
            ToolButton {
                text: win.dark ? "☀" : "☾"
                font.pixelSize: 20
                onClicked: win.dark = !win.dark
            }
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: "Home.qml"
        pushEnter: Transition { PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 180 } }
        pushExit:  Transition {}
        popEnter:  Transition {}
        popExit:   Transition { PropertyAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }
    }

    // Громкость: aplay её не знает — после драга слайдера (дебаунс ~300 мс)
    // перегенерируем scaled-копии wav и меняем каталог AudioKit'у.
    Timer {
        id: rescaleSounds
        interval: 300
        onTriggered: AudioKit.soundsDir = bridge.rescaleSounds()
    }

    ToolTip {
        id: saveError
        parent: win.contentItem
        x: (parent.width - width) / 2
        y: parent.height - height - 12
    }

    Connections {
        target: bridge
        function onSaveFailed(message) { saveError.show(message, 5000) }
        function onPhaseChanged() {
            if (bridge.phase === GameBridge.Playing) {
                // Setup теперь не на дне стека — ориентируемся на текущий экран
                const cur = stack.currentItem
                if (!cur || cur.objectName === "VeilPage")
                    // хот-сит: после ширмы игра идёт ВМЕСТО неё, Veil не
                    // переживает раунд под GamePage
                    stack.replace("GamePage.qml")
                else if (cur.objectName !== "GamePage")
                    stack.push("GamePage.qml")
            } else if (bridge.phase === GameBridge.MakerSecret) {
                // хот-сит: «загадай число» идёт вместо текущей страницы,
                // стек матча не разрастается (Setup/Veil/GamePage сменяются)
                stack.replace("HotseatSecretPage.qml")
            } else if (bridge.phase === GameBridge.Veil) {
                stack.replace("VeilPage.qml")
            } else if (bridge.phase === GameBridge.Setup && stack.depth > 1) {
                stack.pop(null)
            }
        }
        function onResolutionChanged() { applyResolution() }
        function onFullscreenChanged() { applyFullscreen() }
        function onVolumeChanged() { rescaleSounds.restart() }
    }
}
