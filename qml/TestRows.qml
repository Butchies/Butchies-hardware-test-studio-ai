import QtQuick
import HTS
import QtQuick.Layouts

// Zeigt die Schritte des laufenden oder letzten Tests mit animierten Fortschrittsbalken.
ColumnLayout {
    id: root
    property var groups: []
    spacing: 0

    function groupOk(g) { return groups.length === 0 || groups.indexOf(g) >= 0 }

    Text {
        visible: !bench.running && bench.rows.length === 0
        Layout.fillWidth: true
        Layout.topMargin: 8
        wrapMode: Text.WordWrap
        text: "Noch kein Test gestartet. Mit dem Knopf oben startest du den Test; alle Ergebnisse werden in der Datenbank gespeichert."
        color: Theme.muted
        font.pixelSize: 14
        font.family: Theme.font
    }

    Repeater {
        model: bench.rows
        delegate: Item {
            id: row
            visible: root.groupOk(modelData.group)
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? 66 : 0
            opacity: modelData.state === "wartet" ? 0.6 : 1.0
            Behavior on opacity { NumberAnimation { duration: 250 } }

            Rectangle { width: parent.width; height: 1; color: "#243040" }

            RowLayout {
                anchors.fill: parent
                anchors.topMargin: 6
                spacing: 16
                ColumnLayout {
                    Layout.preferredWidth: 280
                    Layout.fillWidth: true
                    spacing: 2
                    Text {
                        text: modelData.name
                        color: Theme.text
                        font.pixelSize: 15
                        font.bold: true
                        font.family: Theme.font
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: modelData.tool
                        color: Theme.muted
                        font.pixelSize: 12
                        font.family: Theme.font
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                Rectangle {
                    id: track
                    Layout.preferredWidth: 160
                    Layout.fillWidth: true
                    Layout.maximumWidth: 320
                    height: 8
                    radius: 4
                    color: "#243040"
                    clip: true
                    Rectangle {
                        id: fill
                        visible: modelData.state !== "wartet"
                        height: 8
                        radius: 4
                        color: Theme.statusColor(modelData.status)
                        width: modelData.pct >= 0 ? track.width * modelData.pct : track.width * 0.3
                        Behavior on width { NumberAnimation { duration: 350; easing.type: Easing.OutCubic } }
                        Behavior on color { ColorAnimation { duration: 300 } }
                    }
                    SequentialAnimation {
                        running: modelData.state === "läuft" && modelData.pct < 0
                        loops: Animation.Infinite
                        onRunningChanged: if (!running) fill.x = 0
                        NumberAnimation { target: fill; property: "x"; from: -fill.width; to: track.width; duration: 1100; easing.type: Easing.InOutSine }
                    }
                }
                ColumnLayout {
                    Layout.preferredWidth: 170
                    spacing: 2
                    Text {
                        Layout.alignment: Qt.AlignRight
                        text: modelData.state === "wartet" ? "wartet" : (modelData.state === "läuft" ? "läuft …" : modelData.result)
                        color: modelData.state === "fertig" ? Theme.statusColor(modelData.status) : Theme.muted
                        font.pixelSize: 15
                        font.bold: true
                        font.family: Theme.font
                        Behavior on color { ColorAnimation { duration: 300 } }
                    }
                    Text {
                        Layout.alignment: Qt.AlignRight
                        visible: modelData.state === "fertig"
                        text: Theme.statusText(modelData.status)
                        color: Theme.muted
                        font.pixelSize: 11
                        font.family: Theme.font
                    }
                }
            }
        }
    }
}
