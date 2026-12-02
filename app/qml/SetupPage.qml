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
    // режим выбран карточкой на Home (push-свойство)
    property string mode: "guessing"
    readonly property bool solving: page.mode === "solving"
    // Пресет, точно совпадающий с полями (подсветка); в solving лимита нет —
    // передаём -1, ядро сравнивает только длину и повторы.
    readonly property int preset: bridge.presetForSettings(
        lenSpin.value, repSwitch.checked,
        page.solving ? -1 : limitSpin.value)

    ButtonGroup { id: levelGroup }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(400, parent.width - 32)
        spacing: 12

        Label {
            text: page.solving ? qsTr("Режим: я загадываю")
                               : qsTr("Режим: я отгадываю")
            color: page.win.sub
            font.pixelSize: 12
            Layout.leftMargin: 4
        }

        RowLayout {
            visible: page.solving
            spacing: 8
            Layout.preferredHeight: 48
            Button {
                id: noviceBtn
                text: qsTr("🌱 Новичок")
                checkable: true
                ButtonGroup.group: levelGroup
                Layout.fillWidth: true
            }
            Button {
                id: middleBtn
                text: qsTr("🎯 Средний")
                checkable: true
                checked: true
                ButtonGroup.group: levelGroup
                Layout.fillWidth: true
            }
            Button {
                id: masterBtn
                text: qsTr("🔥 Мастер")
                checkable: true
                ButtonGroup.group: levelGroup
                Layout.fillWidth: true
            }
        }

        Label {
            text: qsTr("Сложность")
            color: page.win.sub
            font.pixelSize: 12
            Layout.leftMargin: 4
        }

        RowLayout {
            spacing: 8
            Layout.preferredHeight: 48
            Repeater {
                model: ["🌱 Новичок", "🎯 Классика", "🔥 Мастер"]
                delegate: Button {
                    id: presetCard
                    required property int index
                    required property string modelData
                    // совпадение с текущими полями — карточка подсвечена
                    property bool selected: page.preset === index
                    text: modelData
                    Layout.fillWidth: true
                    onClicked: {
                        bridge.applyPreset(index)
                        // сначала повторы: у длины потолок зависит от них
                        repSwitch.checked = bridge.allowRepeat
                        lenSpin.value = bridge.length
                        limitSpin.value = bridge.attemptLimit
                        // «лимит» — одна семантика на режим: в solving
                        // attemptLimit пресета идёт в спиннер ходов ИИ
                        // (значение пресетов ≥10 — климп в 10)
                        aiLimitSpin.value = Math.min(10, bridge.attemptLimit)
                    }
                    background: Rectangle {
                        radius: 16
                        color: page.win.card
                        border.width: presetCard.selected ? 2 : 1
                        border.color: presetCard.selected ? page.win.accent
                                                          : page.win.line
                    }
                }
            }
        }

        RowLayout {
            spacing: 12
            Layout.preferredHeight: 48
            Label { text: qsTr("Длина числа"); Layout.fillWidth: true }
            SpinBox {
                id: lenSpin
                Layout.preferredWidth: 150
                from: 2
                // Повторы: 10^7 уже за kMaxSecrets, без повторов P(10,10) влезает.
                to: repSwitch.checked ? 6 : 10
                value: 4
                onToChanged: if (value > to) value = to
                contentItem: Text {
                    text: lenSpin.displayText
                    font: lenSpin.font
                    color: page.win.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideNone
                }
            }
        }

        Label {
            visible: repSwitch.checked && lenSpin.value === 6
            text: qsTr("с повторами максимум 6 цифр")
            color: page.win.sub
            font.pixelSize: 12
            Layout.leftMargin: 4
        }

        RowLayout {
            spacing: 12
            Layout.preferredHeight: 48
            Label { text: qsTr("Повторяющиеся цифры"); Layout.fillWidth: true }
            Switch { id: repSwitch }
        }

        ColumnLayout {
            visible: page.solving
            spacing: 4
            Label {
                text: qsTr("Загадай число")
                color: page.win.sub
                font.pixelSize: 12
                Layout.leftMargin: 4
            }
            TextField {
                id: secretField
                Layout.fillWidth: true
                Layout.preferredHeight: 52
                maximumLength: lenSpin.value
                inputMethodHints: Qt.ImhDigitsOnly
                validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
                font.pixelSize: 24
                font.family: page.win.mono
                horizontalAlignment: TextInput.AlignHCenter
                placeholderText: "• ".repeat(lenSpin.value).trim()
            }
            Label {
                visible: !repSwitch.checked
                text: qsTr("Число не должно повторяться")
                color: page.win.sub
                font.pixelSize: 12
            }
        }

        RowLayout {
            visible: page.solving
            spacing: 12
            Layout.preferredHeight: 48
            Label { text: qsTr("Ходов ИИ"); Layout.fillWidth: true }
            SpinBox {
                id: aiLimitSpin
                Layout.preferredWidth: 150
                from: 5
                to: 10
                value: 5
                contentItem: Text {
                    text: aiLimitSpin.displayText
                    font: aiLimitSpin.font
                    color: page.win.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideNone
                }
            }
        }

        RowLayout {
            visible: !page.solving
            spacing: 12
            Layout.preferredHeight: 48
            Label { text: qsTr("Лимит попыток"); Layout.fillWidth: true }
            SpinBox {
                id: limitSpin
                Layout.preferredWidth: 150
                from: 0
                to: 30
                value: 10
                contentItem: Text {
                    text: limitSpin.displayText
                    font: limitSpin.font
                    color: page.win.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideNone
                }
            }
        }

        Label {
            visible: !page.solving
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
                if (page.solving) {
                    if (secretField.text.length !== lenSpin.value) {
                        errText.text = qsTr("Введите число из %1 цифр").arg(lenSpin.value)
                        return
                    }
                    bridge.startSolving(
                        lenSpin.value, repSwitch.checked,
                        noviceBtn.checked ? GameBridge.Novice
                                          : middleBtn.checked ? GameBridge.Middle
                                                              : GameBridge.Master,
                        secretField.text, aiLimitSpin.value)
                } else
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
