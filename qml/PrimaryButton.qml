import QtQuick
import HTS

Rectangle {
    id: root
    property alias text: label.text
    property bool danger: false
    property bool flat: false
    signal clicked

    implicitWidth: label.implicitWidth + 44
    implicitHeight: 46
    radius: 10
    scale: mouse.pressed ? 0.97 : (mouse.containsMouse ? 1.03 : 1.0)
    color: flat ? (mouse.containsMouse ? Theme.accentSoft : "transparent")
                : (danger ? (mouse.containsMouse ? "#ff8a8a" : Theme.bad)
                          : (mouse.containsMouse ? Theme.accentHover : Theme.accent))
    border.color: flat ? Theme.border : "transparent"
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: label.text
    Accessible.onPressAction: root.clicked()
    Keys.onReturnPressed: root.clicked()
    Keys.onSpacePressed: root.clicked()

    Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    Behavior on color { ColorAnimation { duration: 150 } }

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "transparent"
        border.color: Theme.accentHover
        border.width: root.activeFocus ? 2 : 0
    }

    Text {
        id: label
        anchors.centerIn: parent
        font.pixelSize: 15
        font.bold: true
        font.family: Theme.font
        color: root.flat ? Theme.text : "#14100a"
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
