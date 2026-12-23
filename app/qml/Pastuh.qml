// Изображение пастуха в одиночном режиме. Выбирает SVG по номеру эмоции от ядра.

import QtQuick

Item {
    id: pastuh

    implicitWidth: 150
    implicitHeight: 150

    property int emotion: -1

    // Индекс совпадает с порядком Emotion в src/core/pastuh.hpp.
    readonly property var faces: ["gloating", "doubtful", "angry", "crying", "mocking"]

    Image 
    {
        anchors.fill: parent
        source: "assets/pastuh" + (pastuh.emotion >= 0 ? "_" + pastuh.faces[pastuh.emotion] : "") + ".svg"
        sourceSize.width: 150
        sourceSize.height: 150
        fillMode: Image.PreserveAspectFit
        smooth: true
    }
}
