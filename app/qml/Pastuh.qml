import QtQuick

// Пастух — ИИ-загадчик соло-режима: морда по сигналу bridge.pastuhEmotion
// (int == bc::Emotion) + облачко реплики. Звук молчит: реплики не шумят.
Item {
    id: pastuh

    property var win: null
    implicitWidth: 72
    implicitHeight: 72

    // -1 — до первой реакции (нейтральная морда)
    property int emotion: -1
    property string line: ""
    property bool bubbleShown: false
    // итог партии: облачко не прячем («морда и облачко остаются»)
    property bool pinned: false
    onPinnedChanged: if (pinned) holdTimer.stop()

    readonly property var faces: ["gloating", "doubtful", "angry", "crying", "mocking"]

    // новая эмоция заменяет текущую немедленно (без очереди)
    function react(emotionId) {
        pastuh.emotion = emotionId
        pastuh.line = PlayfulLines.pick(emotionId)
        pastuh.bubbleShown = true
        holdTimer.stop()
        if (!pinned)
            holdTimer.start()
    }

    function resetFace() {
        pastuh.emotion = -1
        pastuh.bubbleShown = false
        holdTimer.stop()
    }

    Timer {
        id: holdTimer
        interval: 2500
        onTriggered: pastuh.bubbleShown = false
    }

    Image {
        id: face
        anchors.fill: parent
        source: "assets/pastuh" + (pastuh.emotion >= 0 ? "_" + pastuh.faces[pastuh.emotion] : "") + ".svg"
        sourceSize.width: 72
        sourceSize.height: 72
        fillMode: Image.PreserveAspectFit
        smooth: true
    }

    PastuhBubble {
        id: bubble
        win: pastuh.win
        text: pastuh.line
        shown: pastuh.bubbleShown
        anchors.right: face.right
        anchors.bottom: face.top
        anchors.bottomMargin: 2
    }
}
