// Экран громкости, разрешения и полноэкранного режима. Передаёт выбор игрока мосту.

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: page
    objectName: "SettingsPage"
    property var win: null
    // Сохраняет ссылку на окно, из которого страница читает палитру и стек переходов.
    onWindowChanged: if (page.window) win = page.window

    readonly property color cSub: win ? win.sub : "gray"
    readonly property color cInk: win ? win.ink : "black"

    // Преобразует число в подпись для активной палитры.
    function n(v) 
    { 
        return page.win && page.win.devilish ? page.win.doom : String(v) 
    }

    // Ищет текущее разрешение в модели списка. Если пункт отсутствует, выбирает стандартный 1280x720.
    function presetIdx() 
    {
        for (let i = 0; i < resCombo.count; ++i) 
        {
            if (resCombo.model.get(i).key === bridge.resolution) 
            {
                return i
            }
        }
        return 1
    }


    // После создания страницы получает доступ к окну, если событие смены окна ещё не пришло.
    Component.onCompleted: 
    { 
        if (!win) win = Window.window 
    }

    Connections 
    {
        target: bridge
        // Синхронизируем поля и при изменениях вне этой страницы, например после сброса прогресса.
        // Синхронизирует ползунок с текущим значением моста.
        function onVolumeChanged() 
        { 
            volSlider.value = bridge.volume 
        }

        // Повторно выбирает пункт списка по сохранённому размеру.
        function onResolutionChanged() 
        { 
            resCombo.currentIndex = page.presetIdx() 
        }

        // Отражает текущее состояние полноэкранного режима в переключателе.
        function onFullscreenChanged() 
        { 
            fullCheck.checked = bridge.fullscreen 
        }
    }

    ColumnLayout 
    {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        width: Math.min(440, parent.width - 32)
        spacing: 14

        Button 
        {
            objectName: "SettingsBack"
            text: qsTr("←  Назад")
            flat: true
            Layout.alignment: Qt.AlignLeft
            // Закрывает страницу настроек и возвращает предыдущую страницу стека.
            onClicked: if (win) win.stackView.pop()
        }

        Label 
        {
            text: qsTr("Настройки")
            font.pixelSize: 22
            font.bold: true
            color: page.cInk
        }

        Label 
        { 
            text: qsTr("🔊  Громкость, %"); 
            color: page.cInk; 
            font.pixelSize: 15 
        }

        RowLayout 
        {
            spacing: 10
            Layout.fillWidth: true
            Slider 
            {
                id: volSlider
                objectName: "VolumeSlider"
                Layout.fillWidth: true
                from: 0; to: 100; stepSize: 1
                snapMode: Slider.SnapAlways
                enabled: AudioKit.soundOn
                value: bridge.volume
                // Отправляет округлённую громкость при пользовательском движении ползунка.
                onMoved: bridge.setVolume(Math.round(volSlider.value))
            }

            Label 
            {
                text: page.n(Math.round(volSlider.value))
                color: page.cSub
                font.pixelSize: 14
            }
        }

        Label 
        { 
            text: qsTr("🖥  Разрешение окна"); 
            color: page.cInk; 
            font.pixelSize: 15 
        }

        ComboBox 
        {
            id: resCombo
            objectName: "ResolutionCombo"
            Layout.fillWidth: true
            textRole: "label"
            model: ListModel 
            {
                ListElement 
                { 
                    key: "1024x768";
                    label: "1024×768 (XGA)";
                    w: 1024; h: 768 
                }

                ListElement 
                { 
                    key: "1280x720";
                    label: "1280×720 (HD)";
                    w: 1280; h: 720 
                }
                
                ListElement 
                { 
                    key: "1366x768";
                    label: "1366×768 (HD)";
                    w: 1366; h: 768 
                }

                ListElement 
                { 
                    key: "1600x900";
                    label: "1600×900 (HD+)";
                    w: 1600; h: 900 
                }

                ListElement 
                { 
                    key: "1920x1080";
                    label: "1920×1080 (Full HD)";
                    w: 1920; h: 1080 
                }
            }

            currentIndex: page.presetIdx()
            // Записывает размер только при выборе пункта пользователем.
            onActivated: bridge.setResolution(resCombo.model.get(currentIndex).key)
            delegate: ItemDelegate {
                required property var modelData
                required property int index
                width: resCombo.width
                text: modelData.label

                enabled: modelData.w <= Screen.desktopAvailableWidth && modelData.h <= Screen.desktopAvailableHeight
                highlighted: resCombo.highlightedIndex === index
            }
        }

        CheckBox 
        {
            id: fullCheck
            objectName: "FullscreenCheck"
            text: qsTr("На весь экран")
            checked: bridge.fullscreen
            // Передаёт переключение полноэкранного режима мосту.
            onToggled: bridge.setFullscreen(checked)
        }

        Item 
        { 
            Layout.fillHeight: true 
        }
    }
}
