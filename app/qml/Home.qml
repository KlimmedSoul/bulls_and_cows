// Главный экран. Открывает настройки одиночной партии или матча вдвоём, а также экран прогресса.

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: home
    objectName: "HomePage"
    property var win: null
    // Сохраняет ссылку на окно, из которого страница читает палитру и стек переходов.
    onWindowChanged: if (home.window) win = home.window
    readonly property bool wide: width >= 720

    // После создания страницы получает доступ к окну, если событие смены окна ещё не пришло.
    Component.onCompleted: 
    {
        if (!win) win = Window.window
    }

    ColumnLayout 
    {
        anchors.centerIn: parent
        width: Math.min(home.wide ? 660 : 340, parent.width - 32)
        spacing: home.wide ? 18 : 12

        Image 
        {
            source: home.win ? home.win.logo : ""
            sourceSize.height: 150
            fillMode: Image.PreserveAspectFit
            Layout.alignment: Qt.AlignHCenter
        }

        Label 
        {
            text: qsTr("Быки и коровы")
            font.pixelSize: home.wide ? 34 : 28
            font.bold: true
            color: home.win ? home.win.ink : "black"
            Layout.alignment: Qt.AlignHCenter
        }

        GridLayout 
        {
            columns: home.wide ? 2 : 1
            columnSpacing: 12
            rowSpacing: 10
            Layout.fillWidth: true
            Layout.topMargin: 6

            ModeCard 
            {
                id: cardGuess
                objectName: "CardGuess"
                win: home.win
                tall: home.wide
                emoji: "🐂"
                title: qsTr("Я отгадываю")
                sub: qsTr("Программа загадает число")
                Layout.fillWidth: true
                Layout.preferredHeight: home.wide ? 170 : 84
                // Открывает общую форму с одиночным режимом по умолчанию.
                onClicked: home.win.stackView.push("SetupPage.qml")
            }

            ModeCard 
            {
                id: cardHotseat
                objectName: "CardHotseat"
                win: home.win
                tall: home.wide
                emoji: "👥"
                title: qsTr("Два игрока")
                sub: qsTr("По очереди на одном устройстве")
                Layout.fillWidth: true
                Layout.preferredHeight: home.wide ? 170 : 84
                // Открывает ту же форму с начальным признаком матча.
                onClicked: home.win.stackView.push("SetupPage.qml", { hotseat: true })
            }
        }

        Button 
        {
            text: qsTr("🏆  Прогресс и рекорды")
            flat: true
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 2
            // Открывает сводку, историю, рекорды и награды.
            onClicked: home.win.stackView.push("ProgressPage.qml")
        }
    }
}
