// Ширма между вводом секрета и началом раунда вдвоём. Позволяет передать устройство отгадывающему.

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: page
    objectName: "VeilPage"
    property var win: null
    // Сохраняет ссылку на окно, из которого страница читает палитру и стек переходов.
    onWindowChanged: if (page.window) win = page.window
    readonly property int guesser: 1 - bridge.hotseatMaker

    ColumnLayout 
    {
        anchors.centerIn: parent
        spacing: 16

        Image 
        {
            source: page.win ? page.win.logo : ""
            sourceSize.height: 96
            fillMode: Image.PreserveAspectFit
            Layout.alignment: Qt.AlignHCenter
        }

        Label 
        {
            text: qsTr("Раунд %1 из 2 · ход игрока %2").arg(page.win.num(bridge.hotseatRound)).arg(page.win.num(page.guesser + 1))
            color: page.win.ink
            font.pixelSize: 24
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }

        Label 
        {
            text: qsTr("Секрет введён и скрыт.\nПередайте устройство второму игроку.")
            color: page.win.sub
            horizontalAlignment: Text.AlignHCenter
            Layout.alignment: Qt.AlignHCenter
        }

        Button 
        {
            id: veilBtn
            text: qsTr("Я игрок %1, начинаю отгадывать").arg(page.win.num(page.guesser + 1))
            highlighted: true
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredHeight: 48
            Layout.topMargin: 12
            // Подтверждает передачу устройства и открывает страницу игры.
            onClicked: bridge.beginGuessing()
        }
    }

    // После создания страницы получает доступ к окну, если событие смены окна ещё не пришло.
    Component.onCompleted: 
    {
        if (!win) win = Window.window
    }
}
