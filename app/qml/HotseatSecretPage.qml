// Ввод секрета в начале раунда вдвоём. Поле скрывает цифры, мост проверяет ввод и открывает ширму.

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: page
    objectName: "HotseatSecretPage"
    property var win: null
    // Сохраняет ссылку на окно, из которого страница читает палитру и стек переходов.
    onWindowChanged: if (page.window) win = page.window
    readonly property int maker: bridge.hotseatMaker

    ColumnLayout 
    {
        anchors.centerIn: parent
        width: Math.min(380, parent.width - 32)
        spacing: 12

        Label 
        {
            text: "🙈"
            font.pixelSize: 44
            Layout.alignment: Qt.AlignHCenter
        }

        Label 
        {
            text: qsTr("Игрок %1, загадайте число").arg(page.win.num(page.maker + 1))
            font.pixelSize: 20
            font.bold: true
            color: page.win.ink
            Layout.alignment: Qt.AlignHCenter
        }

        Label 
        {
            text: qsTr("%1 цифры%2").arg(page.win.num(bridge.length)).arg(bridge.allowRepeat ? "" : qsTr(", без повторов"))
            color: page.win.sub
            font.pixelSize: 13
            Layout.alignment: Qt.AlignHCenter
        }

        TextField 
        {
            id: secretField
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            maximumLength: bridge.length
            inputMethodHints: Qt.ImhDigitsOnly
            echoMode: TextInput.Password
            validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
            font.pixelSize: 24
            font.family: page.win.mono
            horizontalAlignment: TextInput.AlignHCenter
            placeholderText: "• ".repeat(bridge.length).trim()
            // Клавиша Enter запускает ту же проверку секрета, что и кнопка «Готово».
            onAccepted: doneBtn.clicked()
        }

        Label 
        {
            id: errText
            color: page.win.error
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Button 
        {
            id: doneBtn
            text: qsTr("Готово, спрятал")
            highlighted: true
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredHeight: 48
            Layout.topMargin: 6
            enabled: secretField.text.length === bridge.length
            // Передаёт скрытую строку из поля мосту для проверки.
            onClicked: 
            {
                errText.text = ""
                bridge.submitSecret(secretField.text)
            }
        }
    }

    Connections 
    {
        target: bridge
        // Показывает ошибку секрета, чтобы загадывающий мог исправить ввод на этой странице.
        function onErrorOccurred(message) { errText.text = message }
    }

    // После создания страницы получает доступ к окну, если событие смены окна ещё не пришло.
    Component.onCompleted: 
    {
        if (!win)
            win = Window.window
    }
}
