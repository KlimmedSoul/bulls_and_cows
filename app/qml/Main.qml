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

    // токены палитры: 02-design-tokens.md
    property bool dark: false
    readonly property color bull:    dark ? "#F0964B" : "#C2611E"
    readonly property color cow:     dark ? "#6BB6E8" : "#1D6FA5"
    readonly property color success: dark ? "#63BE8B" : "#2E7D4F"
    readonly property color error:   dark ? "#F07B6F" : "#B3392F"
    readonly property color sub:     dark ? "#9AA1B0" : "#6A7080"
    readonly property color card:    dark ? "#1F222A" : "#FFFFFF"
    readonly property color ink:     dark ? "#E9EBEF" : "#1B1E24"
    readonly property string mono: Qt.fontFamilies().includes("JetBrains Mono")
                                   ? "JetBrains Mono" : "monospace"

    Material.theme: win.dark ? Material.Dark : Material.Light
    Material.accent: win.dark ? "#4DD0C0" : "#0F766E"
    Material.background: win.dark ? "#16181D" : "#F5F6F8"
    Material.foreground: win.dark ? "#E9EBEF" : "#1B1E24"

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton {
                text: "←"
                font.pixelSize: 20
                visible: stack.depth > 1
                onClicked: bridge.reset()
            }
            Label {
                text: qsTr("Быки и коровы")
                font.pixelSize: 18
                Layout.leftMargin: stack.depth > 1 ? 0 : 12
            }
            Item { Layout.fillWidth: true }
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
        initialItem: "SetupPage.qml"
        pushEnter: Transition { PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 180 } }
        pushExit:  Transition {}
        popEnter:  Transition {}
        popExit:   Transition { PropertyAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }
    }

    Connections {
        target: bridge
        function onPhaseChanged() {
            if (bridge.phase === GameBridge.Playing && stack.depth < 2)
                stack.push("GamePage.qml")
            else if (bridge.phase === GameBridge.Setup && stack.depth > 1)
                stack.pop(null)
        }
    }
}
