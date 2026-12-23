// Очередь коротких уведомлений о новых достижениях. Показывает по одному уведомлению за раз.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: toast
    property var win: null
    property bool showing: false
    property var queue: []

    // Показывает все награды по порядку, включая несколько наград за один ход.
    function add(title) {
        queue.push(title)
        if (!showing)
            next()
    }

    // При сбросе профиля убирает его незавершённые уведомления.
    function clear() {
        queue = []
        showAnim.stop()
        showing = false
        opacity = 0
    }

    // Показывает следующую награду или скрывает уведомление при пустой очереди.
    function next() {
        if (queue.length === 0) {
            showing = false
            return
        }
        titleText.text = qsTr("🏆 %1").arg(queue.shift())
        showing = true
        AudioKit.playAchievement()
        showAnim.restart()
    }

    width: toastRow.implicitWidth + 24
    height: 40
    radius: 12
    color: win ? win.card : "transparent"
    border.width: 1
    border.color: win ? win.line : "lightgray"
    opacity: 0
    visible: opacity > 0

    RowLayout {
        id: toastRow
        anchors.centerIn: parent
        Label {
            id: titleText
            color: toast.win ? toast.win.ink : "black"
            font.pixelSize: 14
            font.bold: true
        }
    }

    SequentialAnimation {
        id: showAnim
        NumberAnimation { target: toast; property: "opacity"; to: 1; duration: 200 }
        PauseAnimation { duration: 3000 }
        NumberAnimation { target: toast; property: "opacity"; to: 0; duration: 150 }
        // Переключает очередь после завершения анимации.
        onFinished: toast.next()
    }
}
