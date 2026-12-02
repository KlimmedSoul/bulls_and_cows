import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

// Хот-сит «загадай число»: поле под маской (echoMode Password), секрет
// нигде на экране не отображается — инвариант моста, страница лишь собирает ввод.
Page {
    id: page
    objectName: "HotseatSecretPage"
    // Кэш окна — см. комментарий в GamePage.qml (не пересчитывать на null при pop).
    property var win: null
    onWindowChanged: if (page.window) win = page.window
    readonly property int maker: bridge.hotseatMaker  // 0/1 — кто загадывает

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(380, parent.width - 32)
        spacing: 12

        Label {
            text: "🙈"
            font.pixelSize: 44
            Layout.alignment: Qt.AlignHCenter
        }
        Label {
            text: qsTr("Игрок %1, загадайте число")
                  .arg(page.win.num(page.maker + 1))
            font.pixelSize: 20
            font.bold: true
            color: page.win.ink
            Layout.alignment: Qt.AlignHCenter
        }
        Label {
            text: qsTr("%1 цифры%2")
                      .arg(page.win.num(bridge.length))
                      .arg(bridge.allowRepeat ? "" : qsTr(", без повторов"))
            color: page.win.sub
            font.pixelSize: 13
            Layout.alignment: Qt.AlignHCenter
        }

        TextField {
            id: secretField
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            maximumLength: bridge.length
            inputMethodHints: Qt.ImhDigitsOnly
            echoMode: TextInput.Password  // цифровая маска — обязательна
            validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
            font.pixelSize: 24
            font.family: page.win.mono
            horizontalAlignment: TextInput.AlignHCenter
            placeholderText: "• ".repeat(bridge.length).trim()
            onAccepted: doneBtn.clicked()
        }

        Label {
            id: errText
            color: page.win.error
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Button {
            id: doneBtn
            text: qsTr("Готово, спрятал")
            highlighted: true
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredHeight: 48
            Layout.topMargin: 6
            enabled: secretField.text.length === bridge.length
            onClicked: {
                errText.text = ""
                bridge.submitSecret(secretField.text)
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
