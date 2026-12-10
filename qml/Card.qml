import QtQuick
import HTS
import QtQuick.Layouts

Rectangle {
    id: root
    default property alias content: lay.data
    property string title: ""
    property color borderColor: Theme.border
    implicitHeight: lay.implicitHeight + 40
    radius: 12
    color: Theme.panel
    border.color: borderColor
    border.width: 1

    ColumnLayout {
        id: lay
        anchors.fill: parent
        anchors.margins: 20
        spacing: 10
        Text {
            visible: root.title !== ""
            text: root.title.toUpperCase()
            color: Theme.muted
            font.pixelSize: 12
            font.bold: true
            font.letterSpacing: 1
            font.family: Theme.font
        }
    }
}
