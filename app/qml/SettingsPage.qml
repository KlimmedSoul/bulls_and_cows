import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

// Экран «Настройки» (spec-pr-settings): громкость, пресеты разрешения окна,
// полноэкранный. Значения живут в bridge (блок "settings" подписанного сейва),
// к окну и звуку применяет Main.qml по сигналам. Тема остаётся в шапке.
Page {
    id: page
    objectName: "SettingsPage"
    // кэш окна — см. комментарий в GamePage.qml; цвета через guarded-алиасы
    property var win: null
    onWindowChanged: if (page.window) win = page.window

    readonly property color cSub: win ? win.sub : "gray"
    readonly property color cInk: win ? win.ink : "black"

    function n(v) { return page.win && page.win.devilish ? page.win.doom : String(v) }

    // индекс пресета под текущее bridge.resolution; вне списка — 1280×720
    // (мост такие значения и так маппит на дефолт, индекс 1 — он же)
    function presetIdx() {
        for (let i = 0; i < resCombo.count; ++i)
            if (resCombo.model.get(i).key === bridge.resolution)
                return i
        return 1
    }

    Component.onCompleted: { if (!win) win = Window.window }

    Connections {
        target: bridge
        // внешние изменения настроек (в т.ч. clearStats) — на контролы;
        // setVolume/setResolution/setFullscreen из обработчиков пишут те же
        // значения, обратные присваивания — no-op
        function onVolumeChanged() { volSlider.value = bridge.volume }
        function onResolutionChanged() { resCombo.currentIndex = page.presetIdx() }
        function onFullscreenChanged() { fullCheck.checked = bridge.fullscreen }
    }

    ColumnLayout {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        width: Math.min(440, parent.width - 32)
        spacing: 14

        Button {
            objectName: "SettingsBack"
            text: qsTr("←  Назад")
            flat: true
            Layout.alignment: Qt.AlignLeft
            // возврат именно туда, откуда позвали: один pop, без reset партии
            onClicked: if (win) win.stackView.pop()
        }

        Label {
            text: qsTr("Настройки")
            font.pixelSize: 22
            font.bold: true
            color: page.cInk
        }

        // --- Громкость: при mute (⚪︎) задизейблена, значение остаётся в bridge ---
        Label { text: qsTr("🔊  Громкость, %"); color: page.cInk; font.pixelSize: 15 }
        RowLayout {
            spacing: 10
            Layout.fillWidth: true
            Slider {
                id: volSlider
                objectName: "VolumeSlider"
                Layout.fillWidth: true
                from: 0; to: 100; stepSize: 1
                snapMode: Slider.SnapAlways
                enabled: AudioKit.soundOn
                value: bridge.volume
                onMoved: bridge.setVolume(Math.round(volSlider.value))
            }
            Label {
                text: page.n(Math.round(volSlider.value))
                color: page.cSub
                font.pixelSize: 14
            }
        }

        // --- Разрешение: только пресеты; невлазящие в экран — disabled ---
        Label { text: qsTr("🖥  Разрешение окна"); color: page.cInk; font.pixelSize: 15 }
        ComboBox {
            id: resCombo
            objectName: "ResolutionCombo"
            Layout.fillWidth: true
            textRole: "label"
            model: ListModel {
                ListElement { key: "1024x768";  label: "1024×768 (XGA)";         w: 1024; h: 768 }
                ListElement { key: "1280x720";  label: "1280×720 (HD)";          w: 1280; h: 720 }
                ListElement { key: "1366x768";  label: "1366×768 (HD)";          w: 1366; h: 768 }
                ListElement { key: "1600x900";  label: "1600×900 (HD+)";         w: 1600; h: 900 }
                ListElement { key: "1920x1080"; label: "1920×1080 (Full HD)";    w: 1920; h: 1080 }
            }
            currentIndex: page.presetIdx()
            onActivated: bridge.setResolution(resCombo.model.get(currentIndex).key)
            delegate: ItemDelegate {
                required property var modelData
                required property int index
                width: resCombo.width
                text: modelData.label
                // доступная геометрия рабочего стола (без панелей ВМ); в Qt 6 у
                // Screen есть только desktopAvailable* (available* — Qt 5, там undefined)
                enabled: modelData.w <= Screen.desktopAvailableWidth
                         && modelData.h <= Screen.desktopAvailableHeight
                highlighted: resCombo.highlightedIndex === index
            }
        }

        // --- Fullscreen: showFullScreen ↔ showNormal делает Main.qml ---
        CheckBox {
            id: fullCheck
            objectName: "FullscreenCheck"
            text: qsTr("На весь экран")
            checked: bridge.fullscreen
            onToggled: bridge.setFullscreen(checked)
        }

        Item { Layout.fillHeight: true }
    }
}
