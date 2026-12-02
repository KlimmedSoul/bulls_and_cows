import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 860
    height: 620
    minimumWidth: 400
    visible: true
    title: qsTr("Быки и коровы")

    // Home/Setup пушат экраны через окно (id в стеке виден только этому файлу).
    property alias stackView: stack

    // токены палитры «вечерний луг»: 02-design-tokens.md
    property bool dark: false
    readonly property color bull:    dark ? "#F0964B" : "#C2611E"
    readonly property color cow:     dark ? "#6BB6E8" : "#1D6FA5"
    readonly property color success: dark ? "#62C08A" : "#2F8F5B"
    readonly property color error:   dark ? "#F07B6F" : "#B3392F"
    readonly property color sub:     dark ? "#98A2BC" : "#8B7D63"
    readonly property color card:    dark ? "#232E4A" : "#FFFCF3"
    readonly property color line:    dark ? "#33405F" : "#E4D9C3"
    readonly property color ink:     dark ? "#EAE6DA" : "#3B3122"
    readonly property color accent:  dark ? "#6FBE8E" : "#3E7A50"
    readonly property url logo:      dark ? "assets/logo_dark.svg" : "assets/logo.svg"
    readonly property string mono: Qt.fontFamilies().includes("JetBrains Mono")
                                   ? "JetBrains Mono" : "monospace"

    // единственная точка темо-переключения: Material.* токены
    Material.theme: win.dark ? Material.Dark : Material.Light
    Material.accent: win.accent
    Material.background: win.dark ? "#182136" : "#F5EEDF"
    Material.foreground: win.ink

    header: ToolBar {
        Material.primary: win.dark ? "#182136" : "#F5EEDF" // шапка = bg (02-токены)
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton {
                text: "←"
                font.pixelSize: 20
                visible: stack.depth > 1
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
                visible: bridge.phase === GameBridge.Playing && bridge.mode === GameBridge.Solving
                text: bridge.paused ? "▶" : "⏸"
                font.pixelSize: 20
                onClicked: bridge.setPaused(!bridge.paused)
            }
            ToolButton {
                visible: bridge.phase === GameBridge.Playing && bridge.mode === GameBridge.Solving
                // Turbo — служебная скорость (env BC_AI_TURBO для QML-смоуков),
                // пользователю доступен только обычный ход и «Ускорить».
                text: bridge.speed === GameBridge.Normal ? qsTr("Ускорить")
                                                        : qsTr("Замедлить")
                onClicked: bridge.speed = bridge.speed === GameBridge.Normal
                                       ? GameBridge.Fast : GameBridge.Normal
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

    Connections {
        target: bridge
        function onPhaseChanged() {
            if (bridge.phase === GameBridge.Playing) {
                // Setup теперь не на дне стека — ориентируемся на текущий экран
                const cur = stack.currentItem
                if (!cur || cur.objectName !== "GamePage")
                    stack.push("GamePage.qml")
            } else if (bridge.phase === GameBridge.Setup && stack.depth > 1) {
                stack.pop(null)
            }
        }
    }
}
