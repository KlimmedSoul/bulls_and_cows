// Кнопка выбора режима на главном экране. Отвечает за подписи, внешний вид и состояния кнопки.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: card
    property var win: null
    property string emoji: ""
    property string title: ""
    property string sub: ""
    property string hint: ""
    property bool tall: false
    hoverEnabled: true

    // Подпись, эмодзи и пояснение составляют содержимое общей кнопки выбора режима.
    contentItem: ColumnLayout 
    {
        spacing: 4
        Label 
        {
            text: card.emoji
            font.pixelSize: card.tall ? 44 : 30
            Layout.alignment: Qt.AlignHCenter
        }

        Label 
        {
            text: card.title
            font.pixelSize: 17
            font.bold: true
            color: card.win ? card.win.ink : "black"
            Layout.alignment: Qt.AlignHCenter
        }

        Label 
        {
            text: card.sub
            font.pixelSize: 12
            color: card.win ? card.win.sub : "gray"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.alignment: Qt.AlignHCenter
            Layout.leftMargin: 4
            Layout.rightMargin: 4
        }

        Label 
        {
            visible: card.hint !== ""
            text: card.hint
            font.pixelSize: 11
            font.bold: true
            color: card.win ? card.win.accent : "gray"
            Layout.alignment: Qt.AlignHCenter
        }
    }

    background: Rectangle 
    {
        id: cardBg
        radius: 16
        color: card.win ? card.win.card : "white"
        border.width: 1
        border.color: card.win ? card.win.line : "lightgray"
        // Наведение меняет цвет рамки, нажатие усиливает её, отключение уменьшает непрозрачность.
        states: [
            State 
            {
                name: "hover"
                when: card.hovered && card.enabled
                PropertyChanges 
                {
                    target: cardBg
                    border.color: card.win ? card.win.accent : "gray"
                }
            },
            State 
            {
                name: "pressed"
                when: card.down && card.enabled
                PropertyChanges 
                {
                    target: cardBg
                    border.color: card.win ? card.win.accent : "gray"
                    border.width: 2
                }
            },
            State 
            {
                name: "disabled"
                when: !card.enabled
                PropertyChanges 
                { 
                    target: cardBg; 
                    opacity: 0.55 
                }
            }
        ]
        transitions: Transition 
        {
            ColorAnimation { property: "border.color"; duration: 120 }
        }
    }
}
