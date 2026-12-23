// Общее окно подтверждения. Вызывает действие только после нажатия кнопки подтверждения.

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Popup {
    id: pop
    property var win: null
    property string heading: ""
    property string bodyText: ""
    property string yesText: "ОК"
    property string noText: "Отмена"

    signal accepted()

    parent: Overlay.overlay
    modal: true
    closePolicy: Popup.NoAutoClose
    width: Math.min(320, parent ? parent.width - 48 : 320)
    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? (parent.height - height) / 2 : 0

    readonly property color cInk:  win ? win.ink : "black"
    readonly property color cCard: win ? win.card : "white"
    readonly property color cLine: win ? win.line : "lightgray"

    background: Rectangle {
        radius: 16
        color: pop.cCard
        border.width: 1
        border.color: pop.cLine
    }

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 200 } }
    exit:  Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }

    contentItem: ColumnLayout {
        spacing: 12
        Label {
            text: pop.heading
            color: pop.cInk
            font.pixelSize: 18
            font.bold: true
        }
        Label {
            text: pop.bodyText
            color: pop.cInk
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        RowLayout {
            spacing: 8
            Layout.topMargin: 4
            Button {
                text: pop.noText
                flat: true
                Layout.fillWidth: true
                // Отмена просто закрывает окно подтверждения.
                onClicked: pop.close()
            }
            Button {
                text: pop.yesText
                highlighted: true
                Material.background: pop.win ? pop.win.accent : "green"
                Material.foreground: "white"
                Layout.fillWidth: true
                // Закрывает окно и сигналом accepted подтверждает действие на вызывающей странице.
                onClicked: { pop.close(); pop.accepted() }
            }
        }
    }
}
