import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: page
    objectName: "SetupPage"
    // Кэш окна — см. комментарий в GamePage.qml (не пересчитывать на null при pop).
    property var win: null
    onWindowChanged: if (page.window) win = page.window
    // режим выбран карточкой на Home (push-свойство); мост пока играет только Guessing
    property string mode: "guessing"

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(400, parent.width - 32)
        spacing: 12

        Label {
            text: page.mode === "solving" ? qsTr("Режим: я загадываю")
                                          : qsTr("Режим: я отгадываю")
            color: page.win.sub
            font.pixelSize: 12
            Layout.leftMargin: 4
        }

        RowLayout {
            spacing: 12
            Layout.preferredHeight: 48
            Label { text: qsTr("Длина числа"); Layout.fillWidth: true }
            SpinBox { id: lenSpin; Layout.preferredWidth: 120; from: 2; to: 10; value: 4 }
        }

        RowLayout {
            spacing: 12
            Layout.preferredHeight: 48
            Label { text: qsTr("Повторяющиеся цифры"); Layout.fillWidth: true }
            Switch { id: repSwitch }
        }

        RowLayout {
            spacing: 12
            Layout.preferredHeight: 48
            Label { text: qsTr("Лимит попыток"); Layout.fillWidth: true }
            SpinBox { id: limitSpin; Layout.preferredWidth: 120; from: 0; to: 30; value: 10 }
        }

        Label {
            text: limitSpin.value === 0 ? qsTr("0 — играть без лимита") : ""
            color: page.win.sub
            font.pixelSize: 12
        }

        Label {
            id: errText
            color: page.win.error
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Button {
            id: startBtn
            text: qsTr("Начать")
            highlighted: true
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 8
            onClicked: {
                errText.text = ""
                bridge.startGame(lenSpin.value, repSwitch.checked, limitSpin.value)
            }
        }
    }

    Connections {
        target: bridge
        function onErrorOccurred(message) { errText.text = message }
    }

    Component.onCompleted: {
        if (!win)
            win = Window.window
    }
}
