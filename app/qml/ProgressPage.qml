/*
    Экран прогресса. Показывает сводку, рекорды, историю и достижения из GameBridge.
    Здесь же игрок может сбросить сохранение через подтверждение.
*/

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: page
    objectName: "ProgressPage"
    property var win: null
    // Сохраняет ссылку на окно, из которого страница читает палитру и стек переходов.
    onWindowChanged: if (page.window) win = page.window

    readonly property color cCard:    win ? win.card : "transparent"
    readonly property color cLine:    win ? win.line : "lightgray"
    readonly property color cSub:     win ? win.sub : "gray"
    readonly property color cInk:     win ? win.ink : "black"
    readonly property color cSuccess: win ? win.success : "#2F8F5B"
    readonly property color cError:   win ? win.error : "#B3392F"
    readonly property string cMono:   win ? win.mono : "monospace"

    // Привязки обновляются по сигналам моста после записи партии, сброса или награды.
    readonly property var summary: bridge.statsSummary
    readonly property var records: bridge.recordsList
    readonly property var history: bridge.historyList
    readonly property var achievements: bridge.achievementsList

    readonly property string hiddenLabel: "???????"

    // Форматирует показатели для текущего оформления.
    function n(v) 
    { 
        return page.win && page.win.devilish ? page.win.doom : String(v) 
    }

    // Выбирает правильную форму подписи для чисел в сводке и истории.
    function plural(num, one, few, many) 
    {
        const a = num % 100, b = num % 10
        if (a >= 11 && a <= 14) return many
        if (b === 1) return one
        if (b >= 2 && b <= 4) return few
        return many
    }

    // Преобразует сохранённую дату в компактный вид для списка.
    function fmtDate(iso) 
    {
        const md = iso.slice(5, 10).replace("-", ".")
        const hm = iso.slice(11)
        return hm === "" ? md : md + " " + hm
    }

    // После создания страницы получает доступ к окну, если событие смены окна ещё не пришло.
    Component.onCompleted: 
    {
        if (!win) win = Window.window
    }

    ColumnLayout 
    {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        width: Math.min(560, parent.width - 32)
        spacing: 12

        Rectangle 
        {
            visible: bridge.tampered
            Layout.fillWidth: true
            Layout.preferredHeight: tampCol.implicitHeight + 24
            radius: 12
            color: page.cCard
            border.width: 1
            border.color: page.cError
            ColumnLayout 
            {
                id: tampCol
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10
                Label 
                {
                    text: qsTr("Читерить в такой простой игре? Ты серьезно?")
                    color: page.cError
                    font.pixelSize: 15
                    font.bold: true
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                Button 
                {
                    objectName: "DevilResetBtn"
                    text: qsTr("🔥 Сбросить прогресс")
                    highlighted: true
                    Layout.alignment: Qt.AlignHCenter
                    // У кнопки восстановления сразу запрашивает создание нового профиля.
                    onClicked: bridge.clearStats()
                }
            }
        }

        // Индекс вкладки выбирает содержимое в StackLayout ниже.
        TabBar 
        {
            id: bar
            Layout.fillWidth: true
            TabButton { text: qsTr("📊  Статистика") }
            TabButton { text: qsTr("🏅  Рекорды") }
            TabButton { text: qsTr("🕘  История") }
            TabButton { objectName: "AchievementsTab"; text: qsTr("🏆  Награды") }
        }

        StackLayout 
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: bar.currentIndex

            ColumnLayout 
            {
                spacing: 16

                RowLayout 
                {
                    spacing: page.width >= 560 ? 32 : 20
                    ColumnLayout 
                    {
                        spacing: 0
                        Label 
                        { 
                            text: page.n(page.summary.played); 
                            font.pixelSize: 34
                            font.family: page.cMono; 
                            color: page.cInk; 
                            font.bold: true 
                        }
                        Label { 
                            text: qsTr("сыграно"); 
                            color: page.cSub; 
                            font.pixelSize: 12 
                        }
                    }

                    ColumnLayout 
                    {
                        spacing: 0
                        Label 
                        { 
                            text: page.n(page.summary.won); 
                            font.pixelSize: 34
                            font.family: page.cMono; 
                            color: page.cSuccess; 
                            font.bold: true 
                        }
                        Label 
                        { 
                            text: qsTr("побед"); 
                            color: page.cSub; 
                            font.pixelSize: 12 
                        }
                    }

                    ColumnLayout 
                    {
                        spacing: 0
                        Label 
                        { 
                            text: page.n(page.summary.winrate) + "%"; 
                            font.pixelSize: 34
                            font.family: page.cMono; 
                            color: page.cInk; 
                            font.bold: true 
                        }

                        Label 
                        { 
                            text: qsTr("винрейт"); 
                            color: page.cSub; 
                            font.pixelSize: 12 
                        }
                    }

                    ColumnLayout 
                    {
                        spacing: 0
                        Label 
                        { 
                            text: page.n(page.summary.avgAttempts.toFixed(1)); 
                            font.pixelSize: 34
                            font.family: page.cMono; 
                            color: page.cInk; 
                            font.bold: true 
                        }

                        Label 
                        { 
                            text: qsTr("среднее попыток"); 
                            color: page.cSub; 
                            font.pixelSize: 12 
                        }
                    }
                    Item 
                    { 
                        Layout.fillWidth: true 
                    }
                }

                Item 
                { 
                    Layout.fillHeight: true 
                    }

                Button 
                {
                    objectName: "ClearStatsBtn"
                    text: qsTr("Сброс статистики")
                    flat: true
                    visible: !bridge.tampered
                    Layout.alignment: Qt.AlignHCenter
                    Layout.bottomMargin: 8
                    // В обычном режиме просит подтвердить сброс прогресса.
                    onClicked: resetPop.open()
                }
            }

            Item 
            {
                ListView 
                {
                    anchors.fill: parent
                    anchors.topMargin: 4
                    anchors.bottomMargin: 8
                    clip: true
                    spacing: 6
                    model: page.records
                    visible: page.records.length > 0
                    delegate: Rectangle 
                    {
                        required property var modelData
                        width: ListView.view.width
                        height: 42
                        radius: 10
                        color: page.cCard
                        border.width: 1
                        border.color: page.cLine
                        RowLayout 
                        {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 10
                            Label 
                            {
                                text: page.n(modelData.attempts) + " "
                                      + page.plural(modelData.attempts, "попытка", "попытки", "попыток")
                                      + " · " + modelData.settings + " · " + page.fmtDate(modelData.isoDate)
                                font.family: page.cMono; 
                                font.pixelSize: 14; 
                                color: page.cInk
                            }
                            Item 
                            {
                                Layout.fillWidth: true 
                            }
                        }
                    }
                }

                Label 
                {
                    anchors.centerIn: parent
                    visible: page.records.length === 0
                    text: qsTr("Пока нет побед — сыграйте партию")
                    color: page.cSub; font.pixelSize: 12
                }
            }

            Item 
            {
                ListView 
                {
                    anchors.fill: parent
                    anchors.topMargin: 4
                    anchors.bottomMargin: 8
                    clip: true
                    spacing: 6
                    model: page.history
                    visible: page.history.length > 0

                    delegate: Rectangle 
                    {
                        required property var modelData
                        width: ListView.view.width
                        height: 42
                        radius: 10
                        color: page.cCard
                        border.width: 1
                        border.color: page.cLine

                        RowLayout 
                        {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 10
                            Label 
                            {
                                text: modelData.won ? "✔" : "✘"
                                color: modelData.won ? page.cSuccess : page.cError
                            }
                            
                            Label 
                            {
                                text: modelData.settings + " · "
                                      + page.n(modelData.attempts) + " "
                                      + page.plural(modelData.attempts, "попытка", "попытки", "попыток")
                                      + " · " + page.fmtDate(modelData.isoDate)
                                font.family: page.cMono; 
                                font.pixelSize: 13; 
                                color: page.cInk
                            }

                            Item 
                            { 
                                Layout.fillWidth: true 
                            }
                        }
                    }
                }

                Label 
                {
                    anchors.centerIn: parent
                    visible: page.history.length === 0
                    text: qsTr("История пуста — сыграйте партию")
                    color: page.cSub; font.pixelSize: 12
                }
            }

            Item 
            {
                GridView 
                {
                    objectName: "AchievementsGrid"
                    anchors.fill: parent
                    anchors.topMargin: 4
                    anchors.bottomMargin: 8
                    clip: true
                    cellWidth: width / 2
                    cellHeight: 92
                    boundsBehavior: Flickable.StopAtBounds
                    model: page.achievements

                    delegate: Rectangle 
                    {
                        required property var modelData
                        width: GridView.view.cellWidth - 8
                        height: GridView.view.cellHeight - 8
                        objectName: "AchievementTile_" + modelData.id
                        radius: 10
                        color: page.cCard
                        border.width: 1
                        border.color: modelData.date !== "" ? page.cSuccess : page.cLine
                        
                        ColumnLayout 
                        {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 2
                            Label 
                            {
                                text: modelData.date !== "" ? "🏆 " + modelData.title
                                                            : "🔒 " + page.hiddenLabel
                                color: modelData.date !== "" ? page.cSuccess : page.cSub
                                font.pixelSize: 14
                                font.bold: true
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            Label 
                            {
                                text: modelData.date !== "" ? page.fmtDate(modelData.date)
                                                            : page.hiddenLabel
                                color: page.cSub
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }
        }
    }

    ConfirmPopup 
    {
        id: resetPop
        win: page.win
        heading: qsTr("Точно стереть статистику?")
        bodyText: qsTr("Статистика, рекорды и история будут удалены, настройки тоже.")
        yesText: qsTr("Сбросить")
        // После подтверждения создаёт новый профиль через мост.
        onAccepted: bridge.clearStats()
    }
}
