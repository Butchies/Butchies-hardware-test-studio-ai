import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import HTS

Item {
    id: page

    ScrollView {
        id: sv
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            x: 28
            y: 24
            width: Math.min(sv.availableWidth - 56, 820)
            spacing: 18

            Text { text: "Einstellungen"; color: Theme.text; font.pixelSize: 30; font.bold: true; font.family: Theme.font }

            Card {
                Layout.fillWidth: true
                title: "Treiber"
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "Vor jedem Test schaut das Programm, ob es neuere Treiber gibt. Wenn ja, installiert es sie automatisch. Es wird kein Backup angelegt. Nach einem Treiberwechsel kann ein Neustart nötig sein."
                    color: Theme.muted; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                }
                Switch {
                    text: "Treiber vor dem Test automatisch aktualisieren"
                    checked: appSettings.driverAutoUpdate
                    onToggled: appSettings.driverAutoUpdate = checked
                    contentItem: Text { text: parent.text; color: Theme.text; font.pixelSize: 14; font.family: Theme.font
                                        leftPadding: parent.indicator.width + 10; verticalAlignment: Text.AlignVCenter }
                }
            }

            Card {
                Layout.fillWidth: true
                title: "Overlay (Dauer-Anzeige)"
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "Ein kleines Fenster, das immer im Vordergrund bleibt und CPU-Temperatur, die Temperaturen beider Grafikkarten und die Arbeitsspeicher-Auslastung zeigt. Mit der Maus verschiebbar. In Spielen und Programmen im Vollbild nur sichtbar, wenn diese im randlosen Fenster laufen."
                    color: Theme.muted; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                }
                Switch {
                    text: "Overlay anzeigen"
                    checked: appSettings.overlayEnabled
                    onToggled: appSettings.overlayEnabled = checked
                    contentItem: Text { text: parent.text; color: Theme.text; font.pixelSize: 14; font.family: Theme.font
                                        leftPadding: parent.indicator.width + 10; verticalAlignment: Text.AlignVCenter }
                }
                Switch {
                    text: "Mausklicks durchlassen (dann nicht verschiebbar)"
                    checked: appSettings.overlayClickThrough
                    onToggled: appSettings.overlayClickThrough = checked
                    contentItem: Text { text: parent.text; color: Theme.text; font.pixelSize: 14; font.family: Theme.font
                                        leftPadding: parent.indicator.width + 10; verticalAlignment: Text.AlignVCenter }
                }
            }

            Card {
                Layout.fillWidth: true
                title: "Lokale KI (optional)"
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "Die eingebaute Analyse mit deutscher Wissensbasis funktioniert immer offline. Für freie, genauere Auswertungen kannst du zusätzlich einen lokalen KI-Server eintragen, der die OpenAI-Schnittstelle versteht (zum Beispiel Ollama oder llama.cpp, etwa auf deinem Mini-PC)."
                    color: Theme.muted; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                }
                Text { text: "Adresse des KI-Servers"; color: Theme.muted; font.pixelSize: 13; font.family: Theme.font }
                TextField {
                    Layout.fillWidth: true
                    text: ai.aiUrl
                    placeholderText: "http://127.0.0.1:11434"
                    color: Theme.text
                    font.pixelSize: 14
                    selectByMouse: true
                    background: Rectangle { radius: 8; color: "#0f1419"; border.color: parent.activeFocus ? Theme.accent : Theme.border }
                    onEditingFinished: ai.aiUrl = text
                }
                Text { text: "Modellname (leer lassen für den Standard des Servers)"; color: Theme.muted; font.pixelSize: 13; font.family: Theme.font }
                TextField {
                    Layout.fillWidth: true
                    text: ai.aiModel
                    placeholderText: "z. B. qwen2.5:7b"
                    color: Theme.text
                    font.pixelSize: 14
                    selectByMouse: true
                    background: Rectangle { radius: 8; color: "#0f1419"; border.color: parent.activeFocus ? Theme.accent : Theme.border }
                    onEditingFinished: ai.aiModel = text
                }
            }

            Card {
                Layout.fillWidth: true
                title: "Daten und Werkzeuge"
                Text { text: "Datenbank: " + db.path; color: Theme.text; font.pixelSize: 14; font.family: Theme.font; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "Mitgelieferte Werkzeuge liegen im Unterordner „tools“ des Programms: LibreHardwareMonitor (Sensoren), 7-Zip (Kompressionstest) und DiskSpd (Laufwerkstest). Das Programm braucht Administratorrechte, damit Sensoren und Ereignisprotokolle lesbar sind."
                    color: Theme.muted; font.pixelSize: 14; lineHeight: 1.3; font.family: Theme.font
                }
            }
            Item { Layout.preferredHeight: 20 }
        }
    }
}
