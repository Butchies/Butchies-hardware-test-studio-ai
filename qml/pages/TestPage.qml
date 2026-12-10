import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import HTS

Item {
    id: page
    property string mode: "cpu"
    property var groups: []
    property string heading: ""
    property string sub: ""
    property bool minutes: false
    property int selMinutes: 15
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
                    Text { text: page.heading; color: Theme.text; font.pixelSize: 30; font.bold: true; font.family: Theme.font }
                    Text { text: page.sub; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                }
                PrimaryButton {
                    text: bench.running && bench.mode === page.mode ? "Test stoppen" : "Test starten"
                    danger: bench.running && bench.mode === page.mode
                    opacity: bench.running && bench.mode !== page.mode ? 0.4 : 1
                    onClicked: {
                        if (bench.running) { if (bench.mode === page.mode) bench.stop() }
                        else { page.aiText = ""; bench.start(page.mode, page.selMinutes) }
                    }
                }
            }

            Card {
                visible: page.minutes
                Layout.fillWidth: true
                title: "Testdauer"
                Flow {
                    Layout.fillWidth: true
                    spacing: 10
                    Repeater {
                        model: [ { m: 5, t: "5 Minuten" }, { m: 15, t: "15 Minuten" }, { m: 60, t: "1 Stunde" },
                                 { m: 480, t: "8 Stunden" }, { m: 1440, t: "24 Stunden" } ]
                        delegate: Chip {
                            text: modelData.t
                            selected: page.selMinutes === modelData.m
                            onClicked: page.selMinutes = modelData.m
                        }
                    }
                }
            }

            Rectangle {
                visible: bench.running && bench.mode === page.mode
                Layout.fillWidth: true
                height: 10; radius: 5; color: "#243040"
                Rectangle {
                    height: parent.height; radius: 5; color: Theme.accent
                    width: parent.width * bench.progress
                    Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }
            }
            Text {
                visible: bench.running && bench.mode === page.mode
                text: bench.status
                color: Theme.muted; font.pixelSize: 13; font.family: Theme.font
            }

            GridLayout {
                Layout.fillWidth: true
                columns: sv.availableWidth > 1000 ? 2 : 1
                columnSpacing: 16
                rowSpacing: 16

                Card {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    title: "Ablauf und Ergebnisse"
                    TestRows { Layout.fillWidth: true; groups: page.groups }
                }
                SensorPanel {
                    Layout.preferredWidth: 320
                    Layout.maximumWidth: 360
                    Layout.fillWidth: sv.availableWidth <= 1000
                    Layout.alignment: Qt.AlignTop
                }
            }

            Card {
                visible: !bench.running && bench.lastSummary !== "" && bench.mode === page.mode
                Layout.fillWidth: true
                title: "KI-Auswertung"
                borderColor: Theme.statusColor(bench.lastVerdict)
                Text {
                    Layout.fillWidth: true
                    text: bench.lastSummary
                    wrapMode: Text.WordWrap
                    color: Theme.text; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                }
                RowLayout {
                    spacing: 12
                    PrimaryButton {
                        flat: true
                        text: ai.busy ? "Lokale KI denkt nach …" : "Lokale KI um genauere Analyse bitten"
                        onClicked: if (!ai.busy) ai.askLocal(ai.runPrompt(bench.lastRunId))
                    }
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
