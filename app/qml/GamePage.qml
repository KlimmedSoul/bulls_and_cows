import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: game
    objectName: "GamePage"
    // Окно кэшируется на первом attached-значении: при pop-переходе StackView
    // страница отсоединяется от окна ещё до уничтожения, и прямая привязка к
    // Window.window пересчитывается в null — все win.* биндинги тогда сыпят
    // TypeError в stderr.
    property var win: null
    onWindowChanged: if (game.window) win = game.window
    readonly property bool solving: bridge.mode === GameBridge.Solving
    // На длинах 7+ колонка попыток уходит в компактный режим без пробелов,
    // иначе столбец распирается и наезжает на Б/К.
    readonly property int attemptW: bridge.length <= 6
                                    ? bridge.length * 24 + 8
                                    : bridge.length * 12 + 8
    readonly property int attemptFont: bridge.length <= 6 ? 20 : 15
    // последняя строка — из уже синхронизированной модели, без чтения bridge.history
    readonly property var lastRow: rows.count > 0 ? rows.get(rows.count - 1) : null

    ListModel { id: rows }

    // лента «Ход мыслей» (Solving): фразы thoughtReady, после Won/Lost
    // последняя остаётся видимой
    ListModel { id: thoughtModel }

    function plural(n, one, few, many) {
        const a = n % 100, b = n % 10
        if (a >= 11 && a <= 14) return many
        if (b === 1) return one
        if (b >= 2 && b <= 4) return few
        return many
    }

    function syncRows() {
        const h = bridge.history
        if (rows.count === h.length - 1) {
            rows.append(h[h.length - 1])
        } else {
            rows.clear()
            for (let i = 0; i < h.length; ++i)
                rows.append(h[i])
        }
    }

    Component.onCompleted: {
        syncRows()
        if (!win)
            win = Window.window
    }

    Connections {
        target: bridge
        function onHistoryChanged() {
            game.syncRows()
            guessField.clear()
        }
        function onErrorOccurred(message) { errText.text = message }
        function onHintReady(position, digit) {
            hintText.text = qsTr("Цифра %1 на позиции %2").arg(digit).arg(position)
        }
        function onThoughtReady(text) {
            thoughtModel.append({ text: text })
            thoughtView.positionViewAtEnd()
        }
        function onPhaseChanged() {
            if (bridge.phase === GameBridge.Playing) {
                hintText.text = ""
                thoughtModel.clear()  // новая партия — чистая лента
            } else if (bridge.phase === GameBridge.Won || bridge.phase === GameBridge.Lost)
                endDialog.open()
        }
    }

    GridLayout {
        anchors.fill: parent
        anchors.margins: 16
        columns: game.width >= 600 ? 2 : 1
        columnSpacing: 24
        rowSpacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rowSpan: 2
            Layout.maximumWidth: game.width >= 600 ? 380 : 480
            spacing: 12

            RowLayout {
                spacing: 12
                Label {
                    text: game.solving
                          ? bridge.aiAttemptLimit > 0
                            ? qsTr("Попыток ИИ: %1 / %2").arg(bridge.aiAttemptsUsed).arg(bridge.aiAttemptLimit)
                            : qsTr("Попыток ИИ: %1").arg(bridge.aiAttemptsUsed)
                          : bridge.attemptLimit > 0
                            ? qsTr("Попыток %1 / %2").arg(bridge.attemptsUsed).arg(bridge.attemptLimit)
                            : qsTr("Попыток %1").arg(bridge.attemptsUsed)
                    color: !game.solving && bridge.attemptLimit > 0
                           && bridge.attemptLimit - bridge.attemptsUsed <= 2
                           ? game.win.error : game.win.sub
                    font.pixelSize: 12
                }
                ProgressBar {
                    visible: game.solving ? bridge.aiAttemptLimit > 0
                                          : bridge.attemptLimit > 0
                    Layout.fillWidth: true
                    from: 0
                    to: game.solving ? bridge.aiAttemptLimit : bridge.attemptLimit
                    value: game.solving ? bridge.aiAttemptsUsed : bridge.attemptsUsed
                    Behavior on value { NumberAnimation { duration: 200 } }
                }
            }

            Item { Layout.preferredHeight: 12 }

            // Solving: текущее предположение компьютера
            ColumnLayout {
                visible: game.solving
                Layout.alignment: Qt.AlignHCenter
                spacing: 4
                opacity: bridge.aiThinking ? 0.5 : 1
                Behavior on opacity { NumberAnimation { duration: 180 } }
                Label {
                    text: qsTr("Компьютер предполагает")
                    color: game.win.sub
                    font.pixelSize: 12
                }
                Label {
                    text: bridge.currentAiGuess !== ""
                          ? bridge.currentAiGuess.split("").join(" ")
                          : "• ".repeat(bridge.length).trim()
                    color: game.win.ink
                    font.pixelSize: 40
                    font.bold: true
                    font.family: game.win.mono
                }
                Label {
                    visible: bridge.aiThinking
                    text: qsTr("Думаю…")
                    color: game.win.sub
                    font.pixelSize: 12
                }
            }

            // «Ход мыслей»: ~2 последние фразы думалки, автоподкрутка;
            // после Won/Lost последняя остаётся; в guessing карточки нет.
            Rectangle {
                visible: game.solving
                Layout.fillWidth: true
                Layout.preferredHeight: 68
                radius: 10
                color: game.win.card
                border.width: 1
                border.color: game.win.line
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    anchors.topMargin: 6
                    anchors.bottomMargin: 6
                    spacing: 2
                    Label {
                        text: qsTr("Ход мыслей")
                        color: game.win.sub
                        font.pixelSize: 10
                    }
                    ListView {
                        id: thoughtView
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 2
                        model: thoughtModel
                        onCountChanged: positionViewAtEnd()
                        add: Transition {
                            PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 200 }
                        }
                        delegate: Label {
                            required property var model
                            width: thoughtView.width
                            text: model.text
                            color: game.win.ink
                            font.pixelSize: 12
                            wrapMode: Text.NoWrap
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            RowLayout {
                visible: !game.solving
                Layout.alignment: Qt.AlignHCenter
                spacing: 10
                Label {
                    text: game.lastRow
                          ? game.lastRow.bulls + " " + game.plural(game.lastRow.bulls, "бык", "быка", "быков")
                          : "—"
                    color: game.lastRow ? game.win.bull : game.win.sub
                    font.pixelSize: 40
                    font.bold: true
                    font.family: game.win.mono
                }
                Label { text: "·"; color: game.win.sub; font.pixelSize: 40 }
                Label {
                    text: game.lastRow
                          ? game.lastRow.cows + " " + game.plural(game.lastRow.cows, "корова", "коровы", "коров")
                          : "—"
                    color: game.lastRow ? game.win.cow : game.win.sub
                    font.pixelSize: 40
                    font.bold: true
                    font.family: game.win.mono
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                visible: !game.solving
                spacing: 8
                TextField {
                    id: guessField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 52
                    maximumLength: bridge.length
                    inputMethodHints: Qt.ImhDigitsOnly
                    validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
                    font.pixelSize: 24
                    font.family: game.win.mono
                    horizontalAlignment: TextInput.AlignHCenter
                    placeholderText: "• ".repeat(bridge.length).trim()
                    onAccepted: guessBtn.clicked()
                }
                Button {
                    id: guessBtn
                    text: qsTr("Проверка")
                    highlighted: true
                    enabled: guessField.text.length === bridge.length
                    onClicked: {
                        errText.text = ""
                        bridge.submitGuess(guessField.text)
                    }
                }
                Button {
                    id: hintBtn
                    text: qsTr("💡 Подсказка")
                    flat: true
                    // guessing-only: в solving ряд с вводом скрыт, дублируем явно
                    visible: !game.solving
                    enabled: !bridge.hintUsed && bridge.phase === GameBridge.Playing
                    onClicked: bridge.requestHint()
                }
            }

            Label {
                id: hintText
                visible: text !== ""
                // подсказка остаётся видимой до конца партии — игрок на неё опирается
                opacity: bridge.hintUsed ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 200 } }
                color: game.win.success
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Label {
                id: errText
                color: game.win.error
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Button {
                text: qsTr("Новая игра")
                flat: true
                Layout.alignment: Qt.AlignHCenter
                onClicked: bridge.reset()
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rowSpan: 2
            spacing: 6

            RowLayout {
                spacing: 12
                Label { text: qsTr("№"); color: game.win.sub; font.pixelSize: 12
                        Layout.preferredWidth: 28 }
                Label { text: qsTr("попытка"); color: game.win.sub; font.pixelSize: 12
                        Layout.minimumWidth: 0; Layout.preferredWidth: game.attemptW }
                Label { text: qsTr("Б"); color: game.win.bull; font.pixelSize: 12
                        Layout.minimumWidth: 24; Layout.preferredWidth: 24 }
                Label { text: qsTr("К"); color: game.win.cow; font.pixelSize: 12
                        Layout.minimumWidth: 24; Layout.preferredWidth: 24 }
                Item { Layout.fillWidth: true }
            }

            ListView {
                id: historyView
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 6
                model: rows
                onCountChanged: positionViewAtEnd()
                add: Transition {
                    PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 200 }
                }
                delegate: Rectangle {
                    required property var model
                    width: historyView.width
                    height: 40
                    radius: 10
                    color: game.win.card
                    border.width: 1
                    border.color: game.win.line
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 12
                        Label { text: model.num; color: game.win.sub
                                font.family: game.win.mono; Layout.preferredWidth: 28 }
                        Label { text: bridge.length <= 6
                                       ? model.attempt.split("").join(" ")
                                       : model.attempt
                                font.family: game.win.mono; font.pixelSize: game.attemptFont
                                Layout.minimumWidth: 0; Layout.preferredWidth: game.attemptW
                                elide: Text.ElideMiddle }
                        Label { text: model.bulls; color: game.win.bull
                                font.family: game.win.mono; font.pixelSize: 20
                                Layout.minimumWidth: 24; Layout.preferredWidth: 24 }
                        Label { text: model.cows; color: game.win.cow
                                font.family: game.win.mono; font.pixelSize: 20
                                Layout.minimumWidth: 24; Layout.preferredWidth: 24 }
                        Item { Layout.fillWidth: true }
                    }
                }
            }
        }
    }

    Dialog {
        id: endDialog
        parent: Overlay.overlay
        modal: true
        closePolicy: Popup.NoAutoClose
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2

        contentItem: ColumnLayout {
            spacing: 12
            Label {
                text: game.solving
                      ? bridge.phase === GameBridge.Won ? qsTr("Компьютер победил")
                        : bridge.aiLostByLimit ? qsTr("Компьютер просчитался")
                                              : qsTr("Противоречие")
                      : bridge.phase === GameBridge.Won ? qsTr("Победа!") : qsTr("Поражение")
                color: game.solving
                       ? bridge.phase === GameBridge.Won ? game.win.error : game.win.success
                       : bridge.phase === GameBridge.Won ? game.win.success : game.win.error
                font.pixelSize: 22
                font.bold: true
                Layout.alignment: Qt.AlignHCenter
            }
            Label {
                text: game.solving
                      ? bridge.phase === GameBridge.Won
                        ? qsTr("Компьютер угадал за %1 %2.").arg(bridge.aiAttemptsUsed)
                            .arg(game.plural(bridge.aiAttemptsUsed, "попытку", "попытки", "попыток"))
                        : bridge.aiLostByLimit
                          ? qsTr("Не уложился в %1 попыток. Ты выиграл(а)!").arg(bridge.aiAttemptLimit)
                          : errText.text !== "" ? errText.text
                            : qsTr("Компьютер не смог продолжить.")
                      : bridge.phase === GameBridge.Won
                        ? qsTr("Отгадано за %1 попыток.").arg(bridge.attemptsUsed)
                        : qsTr("Не отгадано за %1 попыток (лимит).").arg(bridge.attemptsUsed)
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            RowLayout {
                spacing: 8
                visible: bridge.secret !== ""
                Label { text: qsTr("Секрет был:"); color: game.win.sub; font.pixelSize: 12 }
                Label {
                    text: bridge.secret.split("").join(" ")
                    font.family: game.win.mono
                    font.pixelSize: 18
                }
            }
            RowLayout {
                spacing: 8
                Layout.topMargin: 4
                Button {
                    text: qsTr("Ещё партию")
                    highlighted: true
                    Layout.fillWidth: true
                    onClicked: {
                        endDialog.close()
                        if (game.solving) {
                            // секрет раскрыт — новая партия требует нового числа:
                            // reset гасит стек до Home, затем Setup с пустым полем секрета
                            bridge.reset()
                            game.win.stackView.push("SetupPage.qml", { mode: "solving" })
                        } else
                            bridge.startGame(bridge.length, bridge.allowRepeat, bridge.attemptLimit)
                    }
                }
                Button {
                    text: qsTr("В меню")
                    flat: true
                    Layout.fillWidth: true
                    onClicked: {
                        endDialog.close()
                        bridge.reset()
                    }
                }
            }
        }
    }
}
