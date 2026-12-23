// Форма настроек партии. Пресеты заполняют поля, а кнопка «Начать» передаёт настройки в мост.

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: page
    objectName: "SetupPage"
    property bool hotseat: false
    property var win: null
    // Сохраняет ссылку на окно, из которого страница читает палитру и стек переходов.
    onWindowChanged: if (page.window) win = page.window

    // Подсветка пресета зависит от текущих значений формы.
    readonly property int preset: bridge.presetForSettings(lenSpin.value, repSwitch.checked, limitSpin.value)

    ColumnLayout 
    {
        anchors.centerIn: parent
        width: Math.min(400, parent.width - 32)
        spacing: 12

        Label 
        {
            text: page.hotseat ? qsTr("Режим: два игрока") : qsTr("Режим: я отгадываю")
            color: page.win.sub
            font.pixelSize: 12
            Layout.leftMargin: 4
        }

        Label 
        {
            text: qsTr("Сложность")
            color: page.win.sub
            font.pixelSize: 12
            Layout.leftMargin: 4
        }

        RowLayout 
        {
            spacing: 8
            Layout.preferredHeight: 48
            Repeater 
            {
                model: ["🌱 Новичок", "🎯 Классика", "🔥 Мастер"]
                delegate: Button 
                {
                    id: presetCard
                    required property int index
                    required property string modelData
                    property bool selected: page.preset === index
                    text: modelData
                    Layout.fillWidth: true
                    // Заполняем поля конфигурацией из ядра. Сначала задаём повторы, от которых зависит предел длины.
                    onClicked: 
                    {
                        const settings = bridge.presetSettings(index)
                        repSwitch.checked = settings.allowRepeat
                        lenSpin.value = settings.length
                        limitSpin.value = settings.attemptLimit
                    }

                    background: Rectangle 
                    {
                        radius: 16
                        color: page.win.card
                        border.width: presetCard.selected ? 2 : 1
                        border.color: presetCard.selected ? page.win.accent : page.win.line
                    }
                }
            }
        }

        RowLayout 
        {
            spacing: 12
            Layout.preferredHeight: 48
            Label 
            { 
                text: qsTr("Длина числа"); 
                Layout.fillWidth: true 
            }

            SpinBox 
            {
                id: lenSpin
                Layout.preferredWidth: 150
                from: 2
                to: repSwitch.checked ? 6 : 10
                value: 4
                // Когда меняется предельная длина, приводит текущее значение к допустимому диапазону.
                onToChanged: if (value > to) value = to
                contentItem: Text 
                {
                    text: page.win.devilish ? page.win.doom : lenSpin.displayText
                    font: lenSpin.font
                    color: page.win.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideNone
                }
            }
        }

        Label 
        {
            visible: repSwitch.checked && lenSpin.value === 6
            text: qsTr("с повторами максимум %1 цифр").arg(page.win.num(6))
            color: page.win.sub
            font.pixelSize: 12
            Layout.leftMargin: 4
        }

        RowLayout 
        {
            spacing: 12
            Layout.preferredHeight: 48
            Label 
            { 
                text: qsTr("Повторяющиеся цифры"); 
                Layout.fillWidth: true 
            }

            Switch 
            { 
                id: repSwitch 
            }
        }

        RowLayout 
        {
            spacing: 12
            Layout.preferredHeight: 48
            Label 
            { 
                text: qsTr("Лимит попыток"); 
                Layout.fillWidth: true 
            }

            SpinBox 
            {
                id: limitSpin
                Layout.preferredWidth: 150
                from: 0
                to: 30
                value: 10
                contentItem: Text 
                {
                    text: page.win.devilish ? page.win.doom : limitSpin.displayText
                    font: limitSpin.font
                    color: page.win.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideNone
                }
            }
        }

        Label 
        {
            text: limitSpin.value === 0 ? qsTr("%1 — играть без лимита").arg(page.win.num(0)) : ""
            color: page.win.sub
            font.pixelSize: 12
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
            id: startBtn
            text: qsTr("Начать")
            highlighted: true
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 8
            // После очистки предыдущей ошибки запускаем режим, выбранный на главном экране.
            onClicked: 
            {
                errText.text = ""
                if (page.hotseat) bridge.startMatch(lenSpin.value, repSwitch.checked, limitSpin.value)
                else bridge.startGame(lenSpin.value, repSwitch.checked, limitSpin.value)
            }
        }
    }

    Connections 
    {
        target: bridge
        // При ошибке запуска оставляет форму открытой и показывает текст от моста.
        function onErrorOccurred(message) { errText.text = message }
    }

    // После создания страницы получает доступ к окну, если событие смены окна ещё не пришло.
    Component.onCompleted: 
    {
        if (!win)
            win = Window.window
    }
}
