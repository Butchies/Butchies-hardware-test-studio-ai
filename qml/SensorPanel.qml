import QtQuick
import HTS
import QtQuick.Layouts

Card {
    id: root
    title: "Live-Sensoren"

    function fmt(v, unit, d) { return v > 0 ? v.toFixed(d === undefined ? 0 : d) + " " + unit : "–" }

    Text {
        visible: !sensors.available
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: "Sensoren nicht verfügbar. Das Programm braucht Administratorrechte; LibreHardwareMonitor wird im Hintergrund gestartet (Web-Server in dessen Optionen aktivieren)."
        color: Theme.warn
        font.pixelSize: 13
        font.family: Theme.font
    }

    component Line: RowLayout {
        property string label
        property string value
        Layout.fillWidth: true
        Text { text: label; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font; Layout.fillWidth: true }
        Text { text: value; color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font }
    }

    Line { label: "CPU-Temperatur"; value: root.fmt(sensors.cpuTemp, "°C") }
    Line { label: "CPU-Takt"; value: root.fmt(sensors.cpuClock, "MHz") }
    Line { label: "CPU-Leistung"; value: root.fmt(sensors.cpuPower, "W") }
    Line { label: "CPU-Auslastung"; value: root.fmt(sensors.cpuLoad, "%") }

    Repeater {
        model: sensors.gpus
        delegate: ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Text {
                text: "GRAFIKKARTE " + (index + 1) + " · " + modelData.name
                color: Theme.muted
                font.pixelSize: 11
                font.bold: true
                font.family: Theme.font
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.topMargin: 8
            }
            Line { label: "Temperatur"; value: root.fmt(modelData.temp, "°C") }
            Line { label: "Auslastung"; value: root.fmt(modelData.load, "%") }
            Line { label: "Grafikspeicher belegt"; value: root.fmt(modelData.vramUsedMb / 1024, "GB", 1) }
        }
    }

    Canvas {
        id: graph
        Layout.fillWidth: true
        Layout.preferredHeight: 70
        Layout.topMargin: 8
        Connections { target: sensors; function onUpdated() { graph.requestPaint() } }
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            var h = sensors.tempHistory
            if (h.length < 2) return
            var maxV = 100, minV = 20
            ctx.strokeStyle = "#f5a524"
            ctx.lineWidth = 2
            ctx.beginPath()
            for (var i = 0; i < h.length; i++) {
                var x = i * width / (h.length - 1)
                var y = height - (Math.max(minV, Math.min(maxV, h[i])) - minV) / (maxV - minV) * height
                if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
            }
            ctx.stroke()
        }
    }
    Text {
        text: "CPU-Temperatur der letzten Minuten"
        color: Theme.muted
        font.pixelSize: 11
        font.family: Theme.font
    }
}
