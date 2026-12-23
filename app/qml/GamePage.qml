/* 
    Экран одиночной партии и раунда вдвоём. Показывает историю, ввод и итог.
    Передаёт попытку в GameBridge. В режиме двух игроков передаёт также ручной вердикт.
*/

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page 
{
    id: game
    objectName: "GamePage"
    property var win: null
    // Сохраняет ссылку на окно, из которого страница читает палитру и стек переходов.
    onWindowChanged: if (game.window) win = game.window
    readonly property int attemptW: bridge.length <= 6 ? bridge.length * 24 + 8 : bridge.length * 12 + 8
    readonly property int attemptFont: bridge.length <= 6 ? 20 : 15
    readonly property var lastRow: rows.count > 0 ? rows.get(rows.count - 1) : null
    readonly property bool ended: bridge.phase === GameBridge.Won || bridge.phase === GameBridge.Lost
    property bool bannerCollapsed: false
    readonly property bool hotseat: bridge.mode === GameBridge.Hotseat
    property int verdictBulls: 0
    property int verdictCows: 0

    ListModel 
    { 
        id: rows 
    }

    // Выбирает одну из трёх форм слова по числу и отдельно обрабатывает 11–14.
    function plural(n, one, few, many) 
    {
        const a = n % 100, b = n % 10

        if (a >= 11 && a <= 14) return many
        if (b === 1) return one
        if (b >= 2 && b <= 4) return few

        return many
    }

    // Обычный ход добавляет одну строку. При сбросе партии собираем модель заново.
    // Берёт готовые строки у моста. Быстрый путь добавляет один ход, общий путь пересобирает модель.
    function syncRows() 
    {
        const h = bridge.history
        if (rows.count === h.length - 1) 
        {
            rows.append(h[h.length - 1])
        }

        else 
        {
            rows.clear()
            for (let i = 0; i < h.length; ++i) 
            {
                rows.append(h[i])
            }
        }
    }


    // Загружает текущую историю в модель и получает окно при первом открытии страницы.
    Component.onCompleted: 
    {
        syncRows()
        if (!win) win = Window.window
    }

    Connections 
    {
        target: bridge
        // После принятой попытки очищаем поля для следующего хода.
        // Обновляет таблицу и очищает текст попытки и значения ручного вердикта.
        function onHistoryChanged() 
        {
            game.syncRows()
            guessField.clear()
            game.verdictBulls = 0
            game.verdictCows = 0
        }

        // Выводит рядом с полем сообщение, возвращённое C++.
        function onErrorOccurred(message) 
        { 
            errText.text = message 
        }

        // Показывает номер позиции и цифру в текстовой подсказке.
        function onHintReady(position, digit) 
        {
            hintText.text = qsTr("Цифра %1 на позиции %2").arg(game.win.num(digit)).arg(game.win.num(position))
        }

        // Сбрасывает состояние персонажа при старте и воспроизводит итоговый звук в фазах Won и Lost.
        function onPhaseChanged() 
        {
            if (bridge.phase === GameBridge.Playing) 
            {
                hintText.text = ""
                pastuh.resetFace()
                pastuh.pinned = false
            } 
            else if (bridge.phase === GameBridge.Won) 
            {
                AudioKit.playWin()
                pastuh.pinned = true
            } 
            else if (bridge.phase === GameBridge.Lost) 
            {
                AudioKit.playLose()
                pastuh.pinned = true
            }

            game.bannerCollapsed = false
        }

        // C++ выбирает индекс эмоции. Pastuh использует его для выбора лица и реплики.
        function onPastuhEmotion(emotion) 
        { 
            pastuh.react(emotion) 
        }

        // Ставит награду в очередь уведомлений и воспроизводит отдельный звук.
        function onAchievementUnlocked(achId, title) 
        {
            AudioKit.playAchievement()
            achToast.add(title)
        }
    }

    AchievementToast 
    {
        id: achToast
        objectName: "AchievementToast"
        z: 100
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 8
        win: game.win
    }

    GridLayout 
    {
        anchors.fill: parent
        anchors.margins: 16
        columns: game.width >= 600 ? 2 : 1
        columnSpacing: 24
        rowSpacing: 16

        ColumnLayout 
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rowSpan: 2
            Layout.maximumWidth: game.width >= 600 ? 380 : 480
            spacing: 12

            RowLayout 
            {
                spacing: 12
                Label 
                {
                    text: bridge.attemptLimit > 0 ? qsTr("Попыток %1 / %2")
                                .arg(game.win.num(bridge.attemptsUsed))
                                .arg(game.win.num(bridge.attemptLimit)) : qsTr("Попыток %1").arg(game.win.num(bridge.attemptsUsed))
                    color: bridge.attemptLimit > 0 && bridge.attemptLimit - bridge.attemptsUsed <= 2 ? game.win.error : game.win.sub
                    font.pixelSize: 12
                }

                ProgressBar 
                {
                    visible: bridge.attemptLimit > 0
                    Layout.fillWidth: true
                    from: 0
                    to: bridge.attemptLimit
                    value: bridge.attemptsUsed
                    Behavior on value 
                    { 
                        NumberAnimation 
                        { 
                            duration: 200 
                        } 
                    }
                }
            }

            Item 
            { 
                Layout.preferredHeight: 12 
            }

            RowLayout 
            {
                Layout.fillWidth: true
                spacing: 10
                Label 
                {
                    text: game.lastRow ? game.win.num(game.lastRow.bulls) + " " + game.plural(game.lastRow.bulls, "бык", "быка", "быков") : "—"
                    color: game.lastRow ? game.win.bull : game.win.sub
                    font.pixelSize: 40
                    font.bold: true
                    font.family: game.win.mono
                    Layout.fillWidth: true
                    Layout.preferredWidth: 190
                    Layout.minimumWidth: 0
                    horizontalAlignment: Text.AlignHCenter
                }

                Label 
                {
                    text: "·"
                    color: game.win.sub
                    font.pixelSize: 40
                    Layout.preferredWidth: implicitWidth
                    Layout.minimumWidth: implicitWidth
                    Layout.maximumWidth: implicitWidth
                }

                Label 
                {
                    text: game.lastRow ? game.win.num(game.lastRow.cows) + " " + game.plural(game.lastRow.cows, "корова", "коровы", "коров") : "—"
                    color: game.lastRow ? game.win.cow : game.win.sub
                    font.pixelSize: 40
                    font.bold: true
                    font.family: game.win.mono
                    Layout.fillWidth: true
                    Layout.preferredWidth: 190
                    Layout.minimumWidth: 0
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Pastuh 
            {
                id: pastuh
                objectName: "Pastuh"
                visible: !game.hotseat
                win: game.win
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 150
                Layout.preferredHeight: 150
            }

            Item 
            { 
                Layout.fillHeight: true 
            }

            RowLayout 
            {
                visible: game.hotseat && bridge.phase === GameBridge.Playing
                Layout.alignment: Qt.AlignHCenter
                spacing: 8

                Label 
                {
                    text: qsTr("🐂")
                    font.pixelSize: 20
                }

                Button 
                {
                    objectName: "BullsDec"
                    flat: true
                    text: "−"
                    font.pixelSize: 18
                    enabled: game.verdictBulls > 0
                    // Уменьшает число быков в черновике ручного вердикта.
                    onClicked: game.verdictBulls -= 1
                }

                Label 
                {
                    text: game.win.num(game.verdictBulls)
                    color: game.win.bull
                    font.pixelSize: 22
                    font.bold: true
                    font.family: game.win.mono
                }

                Button 
                {
                    objectName: "BullsInc"
                    flat: true
                    text: "+"
                    font.pixelSize: 18
                    enabled: game.verdictBulls + game.verdictCows < bridge.length
                    // Увеличивает число быков, пока сумма вердикта помещается в длину секрета.
                    onClicked: game.verdictBulls += 1
                }

                Label 
                {
                    text: qsTr("🐄")
                    font.pixelSize: 20
                    Layout.leftMargin: 12
                }

                Button 
                {
                    objectName: "CowsDec"
                    flat: true
                    text: "−"
                    font.pixelSize: 18
                    enabled: game.verdictCows > 0
                    // Уменьшает число коров в черновике ручного вердикта.
                    onClicked: game.verdictCows -= 1
                }

                Label 
                {
                    text: game.win.num(game.verdictCows)
                    color: game.win.cow
                    font.pixelSize: 22
                    font.bold: true
                    font.family: game.win.mono
                }

                Button 
                {
                    objectName: "CowsInc"
                    flat: true
                    text: "+"
                    font.pixelSize: 18
                    enabled: game.verdictBulls + game.verdictCows < bridge.length
                    // Увеличивает число коров с учётом уже введённых быков.
                    onClicked: game.verdictCows += 1
                }
            }

            RowLayout 
            {
                spacing: 8
                TextField 
                {
                    id: guessField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 52
                    maximumLength: bridge.length
                    inputMethodHints: Qt.ImhDigitsOnly
                    validator: RegularExpressionValidator 
                    { 
                        regularExpression: /^[0-9]*$/ 
                    }
                    font.pixelSize: 24
                    font.family: game.win.mono
                    horizontalAlignment: TextInput.AlignHCenter
                    placeholderText: "• ".repeat(bridge.length).trim()
                    // Клавиша Enter отправляет попытку через тот же обработчик, что и кнопка.
                    onAccepted: guessBtn.clicked()
                }

                Button 
                {
                    // Кнопка выбирает между автоматической проверкой и ручным вердиктом по режиму игры.
                    id: guessBtn
                    text: game.hotseat ? qsTr("Вердикт") : qsTr("Проверка")
                    highlighted: true
                    enabled: guessField.text.length === bridge.length
                    // Вызывает submitGuess для одиночной игры или submitVerdict для матча вдвоём.
                    onClicked: {
                        AudioKit.playClick()
                        errText.text = ""
                        if (game.hotseat) bridge.submitVerdict(guessField.text, game.verdictBulls, game.verdictCows)
                        else bridge.submitGuess(guessField.text)
                    }
                }

                Button 
                {
                    id: hintBtn
                    visible: !game.hotseat
                    text: qsTr("💡 Подсказка")
                    flat: true
                    enabled: !bridge.hintUsed && bridge.phase === GameBridge.Playing
                    // Просит мост открыть цифру и позицию на текущем ходу.
                    onClicked: bridge.requestHint()
                }
            }

            Label 
            {
                id: hintText
                visible: text !== ""
                opacity: bridge.hintUsed ? 1 : 0
                Behavior on opacity 
                { 
                    NumberAnimation 
                    { 
                        duration: 200 
                    } 
                }
                color: game.win.success
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Label 
            {
                id: errText
                color: game.win.error
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Button 
            {
                text: qsTr("Новая игра")
                flat: true
                visible: !game.hotseat
                Layout.alignment: Qt.AlignHCenter
                // Завершает текущую игру и возвращает фазу Setup.
                onClicked: bridge.reset()
            }
        }

        Item 
        {
            id: historyCol
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rowSpan: 2

            ColumnLayout 
            {
                anchors.fill: parent
                spacing: 6

                RowLayout 
                {
                    spacing: 12

                    Label 
                    { 
                        text: qsTr("№");
                        color: game.win.sub;
                        font.pixelSize: 12
                        Layout.preferredWidth: 28 
                    }

                    Label 
                    { 
                        text: qsTr("попытка"); 
                        color: game.win.sub; 
                        font.pixelSize: 12
                        Layout.minimumWidth: 0; 
                        Layout.preferredWidth: game.attemptW 
                    }

                    Label 
                    { 
                        text: qsTr("Б"); 
                        color: game.win.bull; 
                        font.pixelSize: 12
                        Layout.minimumWidth: 24; 
                        Layout.preferredWidth: 24 
                    }

                    Label 
                    { 
                        text: qsTr("К"); 
                        color: game.win.cow; 
                        font.pixelSize: 12
                        Layout.minimumWidth: 24; Layout.preferredWidth: 24 
                    }

                    Item 
                    { 
                        Layout.fillWidth: true 
                    }
                }

                ListView {
                    id: historyView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 6
                    model: rows
                    // При добавлении строк прокручивает таблицу к последнему ходу.
                    onCountChanged: positionViewAtEnd()
                    add: Transition 
                    {
                        NumberAnimation 
                        { 
                            property: "opacity"; 
                            from: 0; to: 1; 
                            duration: 120 
                        }
                    }

                    delegate: Rectangle 
                    {
                        id: row
                        required property var model
                        property real appearShift: 8

                        Behavior on appearShift 
                        {
                            NumberAnimation 
                            { 
                                duration: 120 
                            } 
                        }

                        transform: Translate 
                        { 
                            y: row.appearShift 
                        }

                        // После создания строки завершает её начальное смещение анимацией.
                        Component.onCompleted: row.appearShift = 0
                        width: historyView.width
                        height: 40
                        radius: 10
                        color: game.win.card
                        border.width: 1
                        border.color: game.win.line

                        RowLayout 
                        {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 12
                            
                            Label 
                            { 
                                text: game.win.num(model.num); 
                                color: game.win.sub
                                font.family: game.win.mono; 
                                Layout.preferredWidth: 28 
                            }

                            Label 
                            { 
                                text: game.win.devilish ? game.win.doom : bridge.length <= 6 ? model.attempt.split("").join(" ") : model.attempt
                                font.family: game.win.mono; 
                                font.pixelSize: game.attemptFont
                                Layout.minimumWidth: 0; 
                                Layout.preferredWidth: game.attemptW
                                elide: Text.ElideMiddle 
                            }
                            
                            Label 
                            { 
                                text: game.win.num(model.bulls); 
                                color: game.win.bull
                                font.family: game.win.mono; 
                                font.pixelSize: 20
                                Layout.minimumWidth: 24; 
                                Layout.preferredWidth: 24 
                            }
                            Label 
                            { 
                                text: game.win.num(model.cows); 
                                color: game.win.cow
                                font.family: game.win.mono; 
                                font.pixelSize: 20
                                Layout.minimumWidth: 24; 
                                Layout.preferredWidth: 24 
                            }
                            Item 
                            { 
                                Layout.fillWidth: true 
                            }
                        }
                    }
                }
            }

            Rectangle 
            {
                id: endBanner
                anchors.top: parent.top
                anchors.topMargin: 8
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 16
                height: Math.min(150, bannerCol.implicitHeight + 24)
                radius: 12
                color: game.win.card
                border.width: 1
                border.color: game.win.line
                opacity: game.ended && !game.bannerCollapsed && !game.hotseat ? 0.96 : 0
                visible: opacity > 0
                Behavior on opacity 
                { 
                    NumberAnimation 
                    { 
                        duration: 150 
                    } 
                }

                ColumnLayout 
                {
                    id: bannerCol
                    anchors.fill: parent
                    anchors.margins: 12
                    anchors.rightMargin: 40
                    spacing: 8

                    Label 
                    {
                        text: bridge.phase === GameBridge.Won ? qsTr("Победа!") : qsTr("Поражение")
                        color: bridge.phase === GameBridge.Won ? game.win.success : game.win.error
                        font.pixelSize: 22
                        font.bold: true
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Label 
                    {
                        text: bridge.phase === GameBridge.Won ? qsTr("Отгадано за %1 попыток.").arg(game.win.num(bridge.attemptsUsed)) : qsTr("Не отгадано за %1 попыток (лимит).").arg(game.win.num(bridge.attemptsUsed))
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }

                    RowLayout 
                    {
                        spacing: 8
                        Layout.topMargin: 4
                        Button 
                        {
                            id: endAgainBtn
                            text: qsTr("Ещё партию")
                            highlighted: true
                            Layout.fillWidth: true
                            // Начинает одиночный реванш с текущей длиной, повторами и лимитом.
                            onClicked: bridge.startGame(bridge.length, bridge.allowRepeat, bridge.attemptLimit)
                        }

                        Button 
                        {
                            id: endMenuBtn
                            text: qsTr("В меню")
                            flat: true
                            Layout.fillWidth: true
                            // Завершает текущую игру и возвращает фазу Setup.
                            onClicked: bridge.reset()
                        }
                    }
                }

                Button 
                {
                    id: endBannerClose
                    anchors.top: parent.top
                    anchors.topMargin: 4
                    anchors.right: parent.right
                    anchors.rightMargin: 4
                    flat: true
                    text: "✕"
                    // Сворачивает панель результата до компактной кнопки.
                    onClicked: game.bannerCollapsed = true
                }
            }

            Rectangle 
            {
                id: endChip
                anchors.top: parent.top
                anchors.topMargin: 8
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width - 16, chipRow.implicitWidth + 24)
                height: 32
                radius: 8
                color: game.win.card
                border.width: 1
                border.color: game.win.line
                opacity: game.ended && game.bannerCollapsed && !game.hotseat ? 0.96 : 0
                visible: opacity > 0
                Behavior on opacity 
                { 
                    NumberAnimation 
                    { 
                        duration: 150 
                    } 
                }

                RowLayout 
                {
                    id: chipRow
                    anchors.centerIn: parent
                    spacing: 6
                    Label 
                    {
                        text: qsTr("Итог: %1 · показать").arg(bridge.phase === GameBridge.Won ? qsTr("Победа!") : qsTr("Поражение"))
                        font.pixelSize: 12
                    }
                }

                MouseArea 
                {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    // Раскрывает результат повторно.
                    onClicked: game.bannerCollapsed = false
                }
            }

            Rectangle 
            {
                // После раунда показываем текущий итог, а после второго итог всего матча.
                id: hsBanner
                anchors.top: parent.top
                anchors.topMargin: 8
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 16
                height: Math.min(190, hsCol.implicitHeight + 24)
                radius: 12
                color: game.win.card
                border.width: 1
                border.color: game.win.line
                opacity: game.ended && game.hotseat ? 0.97 : 0
                visible: opacity > 0
                Behavior on opacity 
                { 
                    NumberAnimation 
                    { 
                        duration: 150 
                    } 
                }

                ColumnLayout 
                {
                    id: hsCol
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Label 
                    {
                        text: bridge.matchOver ? qsTr("Матч завершён") : qsTr("Раунд завершён")
                        color: game.win.ink
                        font.pixelSize: 22
                        font.bold: true
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Label 
                    {
                        text: bridge.roundResultText
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }

                    Label 
                    {
                        text: qsTr("Счёт: игрок 1 — %1 · игрок 2 — %2").arg(game.win.num(bridge.hotseatScore[0])).arg(game.win.num(bridge.hotseatScore[1]))
                        color: game.win.sub
                        font.pixelSize: 12
                        Layout.alignment: Qt.AlignHCenter
                    }

                    RowLayout 
                    {
                        spacing: 8
                        Layout.topMargin: 4
                        Button 
                        {
                            id: hsNextBtn
                            objectName: "HotseatNextBtn"
                            visible: !bridge.matchOver
                            text: qsTr("Следующий раунд")
                            highlighted: true
                            Layout.fillWidth: true
                            // Начинает ввод второго секрета с сохранёнными итогами первого раунда.
                            onClicked: bridge.nextRound()
                        }

                        Button 
                        {
                            id: hsRematchBtn
                            objectName: "HotseatRematchBtn"
                            visible: bridge.matchOver
                            text: qsTr("Новый матч")
                            highlighted: true
                            Layout.fillWidth: true
                            // Начинает новый матч с теми же параметрами.
                            onClicked: bridge.startMatch(bridge.length, bridge.allowRepeat, bridge.attemptLimit)
                        }

                        Button 
                        {
                            id: hsMenuBtn
                            objectName: "HotseatMenuBtn"
                            text: qsTr("В меню")
                            flat: true
                            Layout.fillWidth: true
                            // Завершает текущую игру и возвращает фазу Setup.
                            onClicked: bridge.reset()
                        }
                    }
                }
            }
        }
    }
}
