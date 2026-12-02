import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

// Экран 1: стартовый — маскот, карточки режимов, заглушка рекордов.
Page {
    id: home
    objectName: "HomePage"
    // Кэш окна — см. комментарий в GamePage.qml.
    property var win: null
    onWindowChanged: if (home.window) win = home.window
    readonly property bool wide: width >= 720
    // Выбор режима карточкой — навигационный контекст для Setup
    // (мост пока знает только Guessing-партию через startGame).
    property string chosenMode: "guessing"

    Component.onCompleted: {
        if (!win)
            win = Window.window
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(home.wide ? 660 : 340, parent.width - 32)
        spacing: home.wide ? 18 : 12

        Image {
            source: home.win ? home.win.logo : ""
            sourceSize.height: 150
            fillMode: Image.PreserveAspectFit
            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: qsTr("Быки и коровы")
            font.pixelSize: home.wide ? 34 : 28
            font.bold: true
            color: home.win ? home.win.ink : "black"
            Layout.alignment: Qt.AlignHCenter
        }

        GridLayout {
            columns: home.wide ? 3 : 1
            columnSpacing: 12
            rowSpacing: 10
            Layout.fillWidth: true
            Layout.topMargin: 6

            ModeCard {
                id: cardGuess
                objectName: "CardGuess"
                win: home.win
                tall: home.wide
                emoji: "🐂"
                title: qsTr("Я отгадываю")
                sub: qsTr("Программа загадает число")
                Layout.fillWidth: true
                Layout.preferredHeight: home.wide ? 170 : 84
                onClicked: {
                    home.chosenMode = "guessing"
                    home.win.stackView.push("SetupPage.qml", { mode: home.chosenMode })
                }
            }

            ModeCard {
                win: home.win
                tall: home.wide
                emoji: "🐄"
                title: qsTr("Я загадываю")
                sub: qsTr("Программа будет отгадывать")
                hint: qsTr("скоро")
                // Solving-режима в GameBridge ещё нет (ср. gamebridge.hpp).
                enabled: false
                Layout.fillWidth: true
                Layout.preferredHeight: home.wide ? 170 : 84
            }

            ModeCard {
                win: home.win
                tall: home.wide
                emoji: "👥"
                title: qsTr("Два игрока")
                sub: qsTr("По очереди на одном устройстве")
                hint: qsTr("скоро")
                enabled: false
                Layout.fillWidth: true
                Layout.preferredHeight: home.wide ? 170 : 84
            }
        }

        Button {
            text: qsTr("🏆 Пресеты и рекорды")
            flat: true
            enabled: false
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 2
        }
    }
}
