// Облачко реплики. Подбирает размер под текст и плавно появляется рядом с пастухом.

import QtQuick
import QtQuick.Controls

Item {
    id: bubble

    property var win: null
    readonly property color cCard: win ? win.card : "transparent"
    readonly property color cLine: win ? win.line : "lightgray"
    readonly property color cInk:  win ? win.ink : "black"

    property string text: ""
    property bool shown: false

    width: Math.max(48, cardLabel.implicitWidth + 24)
    height: Math.max(24, cardLabel.implicitHeight + 12)
    // Следим за непрозрачностью, чтобы облачко оставалось видимым до окончания исчезновения.
    opacity: shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: 150 } }

    Rectangle 
    {
        anchors.fill: card
        anchors.leftMargin: 2
        anchors.topMargin: 3
        radius: card.radius
        color: bubble.cLine
    }

    Rectangle 
    {
        id: card
        anchors.fill: parent
        radius: 10
        color: bubble.cCard
        border.width: 1
        border.color: bubble.cLine

        Label 
        {
            id: cardLabel
            anchors.centerIn: parent
            text: bubble.text
            color: bubble.cInk
            font.pixelSize: 12
        }

        Rectangle 
        {
            width: 10
            height: 10
            rotation: 45
            color: card.color
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.bottom: parent.bottom
            anchors.bottomMargin: -4
        }
    }
}
