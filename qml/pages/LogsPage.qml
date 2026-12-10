import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import HTS

Item {
    id: page
    property int days: 7
    property int sel: -1
    property string aiText: ""
    readonly property var cur: (sel >= 0 && sel < logs.events.length) ? logs.events[sel] : null

    function levelColor(l) { return l === "Warnung" ? Theme.warn : Theme.bad }

    Connections {
        target: ai
        function onAnswered(t) { page.aiText = t }
        function onFailed(m) { page.aiText = m }
    }
    Connections {
        target: logs
        function onChanged() { if (page.sel >= logs.events.length) page.sel = -1 }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Text { text: "Windows-Protokolle mit KI-Analyse"; color: Theme.text; font.pixelSize: 30; font.bold: true; font.family: Theme.font }
                Text {
                    text: "Liest Fehler, kritische Meldungen und Warnungen aus System und Anwendung. Jeder Eintrag wird auf Deutsch erklärt und in der Datenbank gespeichert."
                    color: Theme.muted; font.pixelSize: 14; font.family: Theme.font; wrapMode: Text.WordWrap; Layout.fillWidth: true
                }
            }
            PrimaryButton {
                text: logs.busy ? "Lese Protokolle …" : "Protokolle lesen"
                opacity: logs.busy ? 0.6 : 1
                onClicked: if (!logs.busy) { page.sel = -1; page.aiText = ""; logs.refresh(page.days) }
            }
        }

        RowLayout {
            spacing: 10
            Text { text: "Zeitraum:"; color: Theme.muted; font.pixelSize: 14; font.family: Theme.font }
            Repeater {
                model: [ { d: 1, t: "24 Stunden" }, { d: 7, t: "7 Tage" }, { d: 30, t: "30 Tage" } ]
                delegate: Chip { text: modelData.t; selected: page.days === modelData.d; onClicked: page.days = modelData.d }
            }
            Item { Layout.fillWidth: true }
            PrimaryButton {
                flat: true
                visible: logs.events.length > 0
                text: ai.busy ? "Lokale KI denkt nach …" : "Gesamtanalyse durch lokale KI"
                onClicked: if (!ai.busy) { page.aiText = ""; page.sel = -1; ai.askLocal(logs.promptOverall()) }
            }
        }

        Text {
            visible: !logs.supported
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: "Die Windows-Ereignisanzeige gibt es nur unter Windows. In dieser Umgebung bleibt die Liste leer."
            color: Theme.warn; font.pixelSize: 14; font.family: Theme.font
        }
        Text {
            visible: logs.summary !== ""
            text: logs.summary
            color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 5
                title: "Einträge"
                ListView {
                    id: list
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: logs.events
                    spacing: 2
                    ScrollBar.vertical: ScrollBar {}
                    add: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 250 } }
                    delegate: Rectangle {
                        width: ListView.view.width - 10
                        height: 62
                        radius: 8
                        color: page.sel === index ? Theme.accentSoft : (hover.containsMouse ? "#1e2833" : "transparent")
                        Behavior on color { ColorAnimation { duration: 140 } }
                        Rectangle { x: 0; y: 8; width: 4; height: parent.height - 16; radius: 2; color: page.levelColor(modelData.level) }
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 8
                            spacing: 2
                            Text { text: modelData.titel; color: Theme.text; font.pixelSize: 14; font.bold: true; font.family: Theme.font; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text {
                                text: modelData.level + " · " + modelData.provider + " " + modelData.id + " · " + modelData.ts.replace("T", " ")
                                color: Theme.muted; font.pixelSize: 12; font.family: Theme.font; elide: Text.ElideRight; Layout.fillWidth: true
                            }
                        }
                        MouseArea { id: hover; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: { page.sel = index; page.aiText = "" } }
                    }
                    Text {
                        visible: list.count === 0
                        anchors.centerIn: parent
                        text: logs.busy ? "Wird gelesen …" : "Noch nichts gelesen"
                        color: Theme.muted; font.pixelSize: 14; font.family: Theme.font
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 6
                title: "KI-Analyse"
                borderColor: page.cur ? page.levelColor(page.cur.level) : Theme.border
                ScrollView {
                    id: dsv
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth
                    clip: true
                    ColumnLayout {
                        width: dsv.availableWidth
                        spacing: 12
                        Text {
                            visible: !page.cur && page.aiText === ""
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: "Wähle links einen Eintrag aus."
                            color: Theme.muted; font.pixelSize: 14; font.family: Theme.font
                        }
                        Text { visible: page.cur; text: page.cur ? page.cur.titel : ""; color: Theme.text; font.pixelSize: 20; font.bold: true; font.family: Theme.font; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                        Repeater {
                            model: page.cur ? [ { h: "Was bedeutet das?", t: page.cur.erklaerung },
                                                { h: "Wahrscheinliche Ursache", t: page.cur.ursache },
                                                { h: "Empfohlene Schritte", t: page.cur.schritte },
                                                { h: "Originalmeldung von Windows", t: page.cur.message } ] : []
                            delegate: ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Text { text: modelData.h; color: Theme.muted; font.pixelSize: 12; font.bold: true; font.family: Theme.font }
                                Text { text: modelData.t; color: Theme.text; font.pixelSize: 14; lineHeight: 1.25; wrapMode: Text.WordWrap; Layout.fillWidth: true; font.family: Theme.font }
                            }
                        }
                        PrimaryButton {
                            visible: page.cur
                            flat: true
                            text: ai.busy ? "Lokale KI denkt nach …" : "Diesen Eintrag von der lokalen KI erklären lassen"
                            onClicked: if (!ai.busy) ai.askLocal(logs.promptFor(page.sel))
                        }
                        Text {
                            visible: page.aiText !== ""
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: page.aiText
                            color: Theme.accentHover; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                        }
                    }
                }
            }
        }
    }
}
