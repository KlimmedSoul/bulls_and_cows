// Изображение и реплика пастуха в одиночном режиме. Выбирает SVG по номеру эмоции от ядра.

import QtQuick

Item {
    id: pastuh

    property var win: null
    implicitWidth: 150
    implicitHeight: 150

    property int emotion: -1
    property string line: ""
    property bool bubbleShown: false
    property bool pinned: false
    onPinnedChanged: if (pinned) holdTimer.stop()

    // Индекс совпадает с порядком Emotion в src/core/pastuh.hpp.
    readonly property var faces: ["gloating", "doubtful", "angry", "crying", "mocking"]

    function react(emotionId) 
    {
        pastuh.emotion = emotionId
        pastuh.line = PlayfulLines.pick(emotionId)
        pastuh.bubbleShown = true
        holdTimer.stop()
        
        if (!pinned) holdTimer.start()
    }

    function resetFace() 
    {
        pastuh.emotion = -1
        pastuh.bubbleShown = false
        holdTimer.stop()
    }

    Timer {
        id: holdTimer
        interval: 2500
        onTriggered: pastuh.bubbleShown = false
    }

    Image 
    {
        id: face
        anchors.fill: parent
        source: "assets/pastuh" + (pastuh.emotion >= 0 ? "_" + pastuh.faces[pastuh.emotion] : "") + ".svg"
        sourceSize.width: 150
        sourceSize.height: 150
        fillMode: Image.PreserveAspectFit
        smooth: true
    }

    PastuhBubble 
    {
        id: bubble
        win: pastuh.win
        text: pastuh.line
        shown: pastuh.bubbleShown

        anchors.left: face.right
        anchors.leftMargin: -28
        anchors.top: face.top
        anchors.topMargin: 6
    }
}
