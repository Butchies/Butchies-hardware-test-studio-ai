import QtQuick
import HTS

Rectangle {
    id: root
    property alias text: label.text
    property bool selected: false
    signal clicked

    implicitWidth: label.implicitWidth + 36
    implicitHeight: 40
    radius: 20
    color: selected ? Theme.accentSoft : (mouse.containsMouse ? "#1e2833" : Theme.panel)
    border.color: selected ? Theme.accent : Theme.border
    scale: mouse.pressed ? 0.96 : 1.0
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: label.text
    Keys.onReturnPressed: root.clicked()
    Keys.onSpacePressed: root.clicked()
    Behavior on color { ColorAnimation { duration: 160 } }
    Behavior on border.color { ColorAnimation { duration: 160 } }
    Behavior on scale { NumberAnimation { duration: 100 } }

    Text {
        id: label
        anchors.centerIn: parent
        color: root.selected ? Theme.accentHover : Theme.text
        font.pixelSize: 14
        font.bold: root.selected
        font.family: Theme.font
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
