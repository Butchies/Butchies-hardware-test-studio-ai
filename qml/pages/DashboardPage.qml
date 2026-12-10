import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import HTS

Item {
    id: page
    property int selMinutes: 10
    property string aiText: ""

    Connections {
        target: ai
        function onAnswered(t) { page.aiText = t }
        function onFailed(m) { page.aiText = m }
    }

    ScrollView {
        id: sv
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            x: 28
            y: 24
            width: sv.availableWidth - 56
            spacing: 18

            RowLayout {
                Layout.fillWidth: true
                spacing: 16
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Text { text: "Übersicht"; color: Theme.text; font.pixelSize: 30; font.bold: true; font.family: Theme.font }
                    Text {
                        text: "Ein Durchlauf prüft CPU, beide Grafikkarten, Arbeitsspeicher, Laufwerk, Dauerlast und die Windows-Fehlerprotokolle. Die KI wertet alles aus."
                        color: Theme.muted; font.pixelSize: 14; font.family: Theme.font; wrapMode: Text.WordWrap; Layout.fillWidth: true
                    }
                }
                PrimaryButton {
                    text: bench.running ? "Test stoppen" : "Komplettest starten"
                    danger: bench.running
                    onClicked: {
                        if (bench.running) bench.stop()
                        else { page.aiText = ""; bench.start("alles", page.selMinutes) }
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                title: "Dauer des Stabilitätsteils im Komplettest"
                Flow {
                    Layout.fillWidth: true
                    spacing: 10
                    Repeater {
                        model: [ { m: 5, t: "5 Minuten" }, { m: 10, t: "10 Minuten" }, { m: 15, t: "15 Minuten" } ]
                        delegate: Chip {
                            text: modelData.t
                            selected: page.selMinutes === modelData.m
                            onClicked: page.selMinutes = modelData.m
                        }
                    }
                }
                Text {
                    text: "Längere Dauertests (bis 24 Stunden) startest du unter „Stabilitätstest“."
                    color: Theme.muted; font.pixelSize: 12; font.family: Theme.font
                }
            }

            Card {
                Layout.fillWidth: true
                title: "Erkannte Hardware"
                Text { visible: !hw.ready; text: "Wird erkannt …"; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font }
                GridLayout {
                    visible: hw.ready
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 20
                    rowSpacing: 8
                    Text { text: "Prozessor"; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font }
                    Text { text: hw.cpuName + " · " + hw.threads + " Threads"; color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font; Layout.fillWidth: true; wrapMode: Text.WordWrap }
                    Text { text: "Arbeitsspeicher"; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font }
                    Text { text: hw.ramGb.toFixed(1) + " GB"; color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font }
                    Repeater {
                        model: hw.gpus
                        delegate: RowLayout {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            spacing: 20
                            Text { text: "Grafikkarte " + (index + 1); color: Theme.muted; font.pixelSize: 14; font.family: Theme.font; Layout.preferredWidth: 110 }
                            Text { text: modelData.name + (modelData.vramGb > 0 ? " · " + modelData.vramGb.toFixed(0) + " GB" : ""); color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font; Layout.fillWidth: true; wrapMode: Text.WordWrap }
                        }
                    }
                    Repeater {
                        model: hw.disks
                        delegate: RowLayout {
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            spacing: 20
                            Text { text: "Laufwerk " + (index + 1); color: Theme.muted; font.pixelSize: 14; font.family: Theme.font; Layout.preferredWidth: 110 }
                            Text { text: modelData; color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font; Layout.fillWidth: true; wrapMode: Text.WordWrap }
                        }
                    }
                }
            }

            Rectangle {
                visible: bench.running
                Layout.fillWidth: true
                height: 10; radius: 5; color: "#243040"
                Rectangle {
                    height: parent.height; radius: 5; color: Theme.accent
                    width: parent.width * bench.progress
                    Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }
            }
            Text { visible: bench.running; text: bench.status; color: Theme.muted; font.pixelSize: 13; font.family: Theme.font }

            Card {
                visible: bench.rows.length > 0
                Layout.fillWidth: true
                title: "Ablauf und Ergebnisse"
                TestRows { Layout.fillWidth: true }
            }

            Card {
                visible: !bench.running && bench.lastSummary !== ""
                Layout.fillWidth: true
                title: "KI-Auswertung des letzten Laufs"
                borderColor: Theme.statusColor(bench.lastVerdict)
                Text {
                    Layout.fillWidth: true
                    text: bench.lastSummary
                    wrapMode: Text.WordWrap
                    color: Theme.text; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                }
                PrimaryButton {
                    flat: true
                    text: ai.busy ? "Lokale KI denkt nach …" : "Lokale KI um genauere Analyse bitten"
                    onClicked: if (!ai.busy) ai.askLocal(ai.runPrompt(bench.lastRunId))
                }
                Text {
                    visible: page.aiText !== ""
                    Layout.fillWidth: true
                    text: page.aiText
                    wrapMode: Text.WordWrap
                    color: Theme.accentHover; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                }
            }
            Item { Layout.preferredHeight: 20 }
        }
    }
}
