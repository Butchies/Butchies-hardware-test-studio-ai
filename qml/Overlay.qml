import QtQuick
import QtQuick.Window
import HTS

// Kleines Dauer-Overlay: Temperaturen von CPU und beiden Grafikkarten sowie Arbeitsspeicher.
// Bleibt immer im Vordergrund, lässt sich mit der Maus verschieben und merkt sich die Position.
Window {
    id: ov
    visible: appSettings.overlayEnabled
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus
           | (appSettings.overlayClickThrough ? Qt.WindowTransparentForInput : 0)
    color: "transparent"
    width: 232
    height: box.implicitHeight + 2
    x: appSettings.overlayX
    y: appSettings.overlayY
    title: "Overlay"

    function tempColor(t, warn, crit) { return t >= crit ? Theme.bad : (t >= warn ? Theme.warn : Theme.ok) }
    function fmtT(t) { return t > 0 ? Math.round(t) + " °C" : "–" }
    readonly property var gpus: sensors.gpus

    component Row2: Item {
        property string label
        property string value
        property color valueColor: Theme.text
        width: parent ? parent.width : 0
        height: 22
        Text { text: label; color: Theme.muted; font.pixelSize: 13; font.family: Theme.font; anchors.verticalCenter: parent.verticalCenter }
        Text { text: value; color: valueColor; font.pixelSize: 14; font.bold: true; font.family: Theme.font
               anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter }
    }

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: "#e60f1419"
        border.color: Theme.border
        border.width: 1

        Column {
            id: box
            x: 14; y: 10
            width: parent.width - 28
            spacing: 2
            Text { text: "BUTCHIES · LIVE"; color: Theme.accent; font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.2; font.family: Theme.font }
            Row2 { label: "CPU"; value: ov.fmtT(sensors.cpuTemp); valueColor: ov.tempColor(sensors.cpuTemp, 85, 95) }
            Repeater {
                model: ov.gpus
                delegate: Row2 {
                    label: "GPU " + (index + 1)
                    value: ov.fmtT(modelData.temp) + (modelData.load > 0 ? "  ·  " + Math.round(modelData.load) + " %" : "")
                    valueColor: ov.tempColor(modelData.temp, 85, 92)
                }
            }
            Row2 {
                label: "RAM"
                value: sensors.ramUsedGb.toFixed(1) + " / " + sensors.ramTotalGb.toFixed(0) + " GB  ·  " + Math.round(sensors.ramPercent) + " %"
                valueColor: sensors.ramPercent >= 90 ? Theme.bad : (sensors.ramPercent >= 80 ? Theme.warn : Theme.text)
            }
            Rectangle {
                width: parent.width; height: 4; radius: 2; color: "#1d2630"
                Rectangle {
                    width: parent.width * Math.min(1, sensors.ramPercent / 100); height: parent.height; radius: 2
                    color: sensors.ramPercent >= 90 ? Theme.bad : Theme.accent
                    Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }
            }
            Text {
                visible: !sensors.available
                width: parent.width
                text: "Temperaturen brauchen Administratorrechte und LibreHardwareMonitor."
                color: Theme.warn; font.pixelSize: 10; wrapMode: Text.WordWrap; font.family: Theme.font
            }
        }
    }

    // Verschieben mit der Maus (nicht im Durchklick-Modus)
    MouseArea {
        anchors.fill: parent
        enabled: !appSettings.overlayClickThrough
        cursorShape: Qt.SizeAllCursor
        onPressed: ov.startSystemMove()
    }
    onXChanged: if (visible) savePos.restart()
    onYChanged: if (visible) savePos.restart()
    Timer {
        id: savePos
        interval: 500
        onTriggered: { appSettings.overlayX = ov.x; appSettings.overlayY = ov.y }
    }
}
