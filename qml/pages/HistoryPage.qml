import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import HTS

Item {
    id: page
    property var runList: db.runs()
    property int selId: -1
    property var detail: ({})
    property var results: []
    property var evs: []
    property string aiText: ""
    property string note: ""

    function reload() {
        runList = db.runs()
        if (selId > 0) {
            detail = db.run(selId)
            results = db.results(selId)
            evs = db.events(selId)
        }
    }
    function pick(id) {
        selId = id
        aiText = ""
        note = ""
        reload()
    }
    function kindName(k) {
        return ({ "alles": "Komplettest", "cpu": "CPU", "gpu": "Grafikkarten", "speicher": "Speicher/Laufwerk",
                  "stabil": "Stabilitätstest", "protokoll": "Windows-Protokolle" })[k] || k
    }

    Connections { target: db; function onChanged() { page.reload() } }
    Connections {
        target: ai
        function onAnswered(t) { page.aiText = t }
        function onFailed(m) { page.aiText = m }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 16

        Text { text: "Verlauf (Datenbank)"; color: Theme.text; font.pixelSize: 30; font.bold: true; font.family: Theme.font }
        Text {
            text: "Alle Testläufe, Messwerte und Windows-Fehlerprotokolle werden gespeichert: " + db.path
            color: Theme.muted; font.pixelSize: 13; font.family: Theme.font; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            Card {
                Layout.preferredWidth: 360
                Layout.fillHeight: true
                title: "Testläufe"
                ListView {
                    id: list
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: page.runList
                    spacing: 2
                    ScrollBar.vertical: ScrollBar {}
                    delegate: Rectangle {
                        width: ListView.view.width - 10
                        height: 60
                        radius: 8
                        color: page.selId === modelData.id ? Theme.accentSoft : (hov.containsMouse ? "#1e2833" : "transparent")
                        Behavior on color { ColorAnimation { duration: 140 } }
                        Rectangle { x: 0; y: 8; width: 4; height: parent.height - 16; radius: 2; color: Theme.statusColor(modelData.verdict) }
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            spacing: 2
                            Text { text: "#" + modelData.id + " · " + page.kindName(modelData.kind); color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font }
                            Text { text: modelData.started.replace("T", " ") + " · " + modelData.n_results + " Werte, " + modelData.n_events + " Meldungen"; color: Theme.muted; font.pixelSize: 12; font.family: Theme.font; elide: Text.ElideRight; Layout.fillWidth: true }
                        }
                        MouseArea { id: hov; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: page.pick(modelData.id) }
                    }
                    Text { visible: list.count === 0; anchors.centerIn: parent; text: "Noch keine Läufe gespeichert"; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font }
                }
            }

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "Details"
                borderColor: page.selId > 0 ? Theme.statusColor(page.detail.verdict) : Theme.border
                ScrollView {
                    id: dsv
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth
                    clip: true
                    ColumnLayout {
                        width: dsv.availableWidth
                        spacing: 12
                        Text { visible: page.selId < 0; text: "Wähle links einen Lauf aus."; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font }
                        ColumnLayout {
                            visible: page.selId > 0
                            Layout.fillWidth: true
                            spacing: 12
                            Text { text: page.detail.summary || ""; color: Theme.text; font.pixelSize: 14; lineHeight: 1.3; wrapMode: Text.WordWrap; Layout.fillWidth: true; font.family: Theme.font }
                            RowLayout {
                                spacing: 10
                                PrimaryButton { flat: true; text: "Als CSV exportieren"; onClicked: { var f = db.exportCsv(page.selId); page.note = f ? "Gespeichert: " + f : "Export fehlgeschlagen" } }
                                PrimaryButton { flat: true; text: ai.busy ? "KI denkt nach …" : "Lokale KI fragen"; onClicked: if (!ai.busy) ai.askLocal(ai.runPrompt(page.selId)) }
                                PrimaryButton { flat: true; text: "Lauf löschen"; onClicked: { var id = page.selId; page.selId = -1; db.deleteRun(id) } }
                            }
                            Text { visible: page.note !== ""; text: page.note; color: Theme.ok; font.pixelSize: 13; font.family: Theme.font; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true }
                            Text { visible: page.aiText !== ""; text: page.aiText; color: Theme.accentHover; font.pixelSize: 14; lineHeight: 1.3; wrapMode: Text.WordWrap; Layout.fillWidth: true; font.family: Theme.font }

                            Text { visible: page.results.length > 0; text: "MESSWERTE"; color: Theme.muted; font.pixelSize: 12; font.bold: true; font.family: Theme.font }
                            Repeater {
                                model: page.results
                                delegate: RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    Rectangle { width: 10; height: 10; radius: 5; color: Theme.statusColor(modelData.status) }
                                    Text { text: modelData.device + " · " + modelData.test; color: Theme.text; font.pixelSize: 14; font.family: Theme.font; Layout.fillWidth: true; wrapMode: Text.WordWrap }
                                    Text { text: Number(modelData.value).toFixed(modelData.value >= 100 ? 0 : 1) + " " + modelData.unit; color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font }
                                }
                            }

                            Text { visible: page.evs.length > 0; text: "WINDOWS-MELDUNGEN"; color: Theme.muted; font.pixelSize: 12; font.bold: true; font.family: Theme.font; Layout.topMargin: 8 }
                            Repeater {
                                model: page.evs
                                delegate: ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text { text: modelData.level + " · " + modelData.titel; color: modelData.level === "Warnung" ? Theme.warn : Theme.bad; font.pixelSize: 14; font.bold: true; font.family: Theme.font; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                                    Text { text: modelData.provider + " " + modelData.event_id + " · " + String(modelData.ts).replace("T", " ") + "\n" + modelData.erklaerung; color: Theme.muted; font.pixelSize: 12; font.family: Theme.font; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
