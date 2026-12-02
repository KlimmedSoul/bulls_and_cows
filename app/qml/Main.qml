import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 420
    height: 640
    visible: true
    title: qsTr("Быки и коровы")

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 16

        Label {
            text: qsTr("Выберите режим")
            font.pixelSize: 22
            Layout.alignment: Qt.AlignHCenter
        }

        Button {
            text: qsTr("Я отгадываю")
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            onClicked: console.log("mode: guess")
        }

        Button {
            text: qsTr("Я загадываю")
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            onClicked: console.log("mode: think")
        }
    }
}
