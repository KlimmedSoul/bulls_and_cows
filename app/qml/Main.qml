/*
    Главное окно игры. Управляет темой, настройками окна и переходами между экранами.
    Слушает сигналы GameBridge и преобразует фазы игры в переходы через StackView.
*/

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1280
    height: 720
    minimumWidth: 400
    visible: true
    title: win.devilish ? qsTr("Быки и Коровы 👹") : qsTr("Быки и коровы")

    property alias stackView: stack

    property bool dark: false
    readonly property bool devilish: bridge.tampered
    readonly property string doom: "66666666"
    // Форматирует число для общего интерфейса. Для профиля с ошибкой используется специальная надпись.
    function num(n) { return devilish ? doom : String(n) }

    // Цвета окна наследуются страницами. Палитра зависит от темы и состояния сохранения.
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
    readonly property string mono: Qt.fontFamilies().includes("JetBrains Mono") ? "JetBrains Mono" : "monospace"

    Material.theme: dark || devilish ? Material.Dark : Material.Light

    // Передаёт звуку подготовленный каталог и применяет сохранённые настройки окна.
    Component.onCompleted: 
    {
        AudioKit.soundsDir = soundsDir
        applyResolution()

        if (bridge.fullscreen) win.showFullScreen()
    }

    // Из строки ширина x высота получает два числа и задаёт размер окна.
    function applyResolution() 
    {
        const wh = bridge.resolution.split("x")
        win.width = parseInt(wh[0], 10)
        win.height = parseInt(wh[1], 10)
    }
    // Входит в полноэкранный режим или возвращает окно к сохранённому размеру.
    function applyFullscreen() 
    {
        if (bridge.fullscreen) 
        {
            win.showFullScreen()
        } 
        else 
        {
            win.showNormal()
            applyResolution()
        }
    }

    Material.accent: win.accent
    Material.background: devilish ? "#1A0508" : dark ? "#182136" : "#F5EEDF"
    Material.foreground: win.ink

    header: ToolBar 
    {
        Material.primary: win.devilish ? "#1A0508" : win.dark ? "#182136" : "#F5EEDF"
        RowLayout 
        {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton 
            {
                text: "←"
                font.pixelSize: 20
                visible: stack.depth > 1 && (!stack.currentItem || stack.currentItem.objectName !== "SettingsPage")
                // Кнопка «Назад» сбрасывает текущую игру и поднимается к корню стека.
                onClicked: 
                {
                    bridge.reset()
                    if (stack.depth > 1) stack.pop(null)
                }
            }

            Label 
            {
                text: qsTr("Быки и коровы")
                font.pixelSize: 18
                Layout.leftMargin: stack.depth > 1 ? 0 : 12
            }

            Item 
            { 
                Layout.fillWidth: true 
            }

            ToolButton 
            {
                objectName: "SettingsToggle"
                text: "⚙"
                font.pixelSize: 20
                visible: !stack.currentItem || stack.currentItem.objectName !== "SettingsPage"
                // Открывает экран настроек поверх страницы, с которой пришёл пользователь.
                onClicked: stack.push("SettingsPage.qml")
            }

            ToolButton 
            {
                objectName: "SoundToggle"
                text: AudioKit.soundOn ? "🔊" : "⚪︎"
                font.pixelSize: 20
                // Меняет флаг звука текущего сеанса в общем объекте AudioKit.
                onClicked: AudioKit.soundOn = !AudioKit.soundOn
            }

            ToolButton 
            {
                text: win.dark ? "☀" : "☾"
                font.pixelSize: 20
                // Переключает светлую и тёмную палитры текущего сеанса.
                onClicked: win.dark = !win.dark
            }
        }
    }

    StackView 
    {
        id: stack
        anchors.fill: parent
        initialItem: "Home.qml"
        pushEnter: Transition { PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 180 } }
        pushExit:  Transition {}
        popEnter:  Transition {}
        popExit:   Transition { PropertyAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }
    }

    // При движении ползунка громкости ждём паузу перед подготовкой новых WAV.
    Timer 
    {
        id: rescaleSounds
        interval: 300
        // После паузы загружает временный набор звуков нужной громкости.
        onTriggered: AudioKit.soundsDir = bridge.rescaleSounds()
    }

    ToolTip 
    {
        id: saveError
        parent: win.contentItem
        x: (parent.width - width) / 2
        y: parent.height - height - 12
    }

    Connections 
    {
        target: bridge
        // Показывает сообщение об ошибке записи на пять секунд.
        function onSaveFailed(message) { saveError.show(message, 5000) }
        // В матче страницы ввода секрета, ширмы и раунда сменяют друг друга в стеке.
        // Playing открывает игру, MakerSecret открывает ввод, Veil открывает ширму, Setup возвращает к меню.
        function onPhaseChanged() {
            if (bridge.phase === GameBridge.Playing) 
            {
                const cur = stack.currentItem
                if (!cur || cur.objectName === "VeilPage") stack.replace("GamePage.qml")
                else if (cur.objectName !== "GamePage") stack.push("GamePage.qml")

            } 
            else if (bridge.phase === GameBridge.MakerSecret) 
            {
                stack.replace("HotseatSecretPage.qml")
            } 
            else if (bridge.phase === GameBridge.Veil) 
            {
                stack.replace("VeilPage.qml")
            } 
            else if (bridge.phase === GameBridge.Setup && stack.depth > 1) 
            {
                stack.pop(null)
            }
        }

        // После изменения настроек применяет новый размер.
        function onResolutionChanged() { applyResolution() }
        // После изменения настроек переключает режим окна.
        function onFullscreenChanged() { applyFullscreen() }
        // Отменяет предыдущую подготовку звука и ждёт окончания движения ползунка.
        function onVolumeChanged() { rescaleSounds.restart() }
    }
}
