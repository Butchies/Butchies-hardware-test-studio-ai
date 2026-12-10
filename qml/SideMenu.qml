import QtQuick
import HTS
import QtQuick.Layouts

// Animiertes Menü: weiches Ein-/Ausklappen, gefedertes Auswahlfeld, gestaffeltes Einblenden,
// Hover-Effekte und pulsierende Anzeige bei laufendem Test.
Rectangle {
    id: root
    property bool expanded: true
    property int current: 0
    signal selected(int index)

    readonly property var items: [
        { t: "Übersicht", s: "Ü" },
        { t: "CPU-Benchmark", s: "C" },
        { t: "Grafikkarten", s: "G" },
        { t: "Speicher & Laufwerke", s: "S" },
        { t: "Stabilitätstest", s: "T" },
        { t: "Windows-Protokolle", s: "W" },
        { t: "Verlauf (Datenbank)", s: "V" },
        { t: "Einstellungen", s: "E" }
    ]

    width: expanded ? 270 : 78
    color: Theme.sidebar
    clip: true
    Behavior on width { NumberAnimation { duration: 280; easing.type: Easing.OutCubic } }

    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: "#243040" }

    // Kopf mit Logo
    Item {
        id: head
        x: 0; y: 0; width: parent.width; height: 84
        Rectangle {
            id: logo
            x: 17; y: 20; width: 44; height: 44; radius: 12
            color: Theme.accent
            Text { anchors.centerIn: parent; text: "H"; font.pixelSize: 24; font.bold: true; color: "#14100a"; font.family: Theme.font }
            SequentialAnimation on scale {
                loops: Animation.Infinite
                NumberAnimation { to: 1.07; duration: 1400; easing.type: Easing.InOutSine }
                NumberAnimation { to: 1.0; duration: 1400; easing.type: Easing.InOutSine }
            }
        }
        Column {
            x: 74; y: 22
            opacity: root.expanded ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 180 } }
            Text { text: "Butchies"; color: Theme.accent; font.pixelSize: 17; font.bold: true; font.family: Theme.font }
            Text { text: "Hardware Test Studio AI"; color: Theme.muted; font.pixelSize: 12; font.family: Theme.font }
        }
    }

    // Ein-/Ausklappen
    Rectangle {
        id: toggle
        x: 17; y: head.height; width: 44; height: 36; radius: 8
        color: tMouse.containsMouse ? Theme.accentSoft : "transparent"
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: root.expanded ? "Menü einklappen" : "Menü ausklappen"
        Keys.onReturnPressed: root.expanded = !root.expanded
        Keys.onSpacePressed: root.expanded = !root.expanded
        Behavior on color { ColorAnimation { duration: 150 } }
        Column {
            anchors.centerIn: parent
            spacing: 4
            Repeater {
                model: 3
                Rectangle {
                    width: index === 1 ? (root.expanded ? 14 : 20) : 20
                    height: 2; radius: 1; color: Theme.text
                    Behavior on width { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }
                }
            }
        }
        MouseArea { id: tMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.expanded = !root.expanded }
    }

    // Einträge
    Item {
        id: list
        x: 0; y: head.height + 52; width: parent.width; height: root.items.length * 54

        Rectangle {
            id: indicator
            x: 10; width: parent.width - 20; height: 48; radius: 10
            y: root.current * 54
            color: Theme.accentSoft
            Behavior on y { SpringAnimation { spring: 4; damping: 0.28; mass: 0.8 } }
            Rectangle { x: 0; y: 10; width: 4; height: parent.height - 20; radius: 2; color: Theme.accent }
        }

        Repeater {
            model: root.items
            delegate: Item {
                id: entry
                property real slide: 0
                x: (1 - slide) * -50
                y: index * 54
                width: list.width
                height: 48
                opacity: slide
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: modelData.t
                Keys.onReturnPressed: root.selected(index)
                Keys.onSpacePressed: root.selected(index)

                SequentialAnimation {
                    id: intro
                    PauseAnimation { duration: 120 + index * 70 }
                    NumberAnimation { target: entry; property: "slide"; from: 0; to: 1; duration: 420; easing.type: Easing.OutBack }
                }
                Component.onCompleted: intro.start()

                Rectangle {
                    anchors.fill: parent
                    anchors.leftMargin: 10; anchors.rightMargin: 10
                    radius: 10
                    color: Theme.accentSoft
                    opacity: eMouse.containsMouse && root.current !== index ? 0.6 : 0
                    Behavior on opacity { NumberAnimation { duration: 150 } }
                }
                Rectangle {
                    id: badge
                    x: 17; anchors.verticalCenter: parent.verticalCenter
                    width: 34; height: 34; radius: 9
                    color: root.current === index ? Theme.accent : "#1e2833"
                    scale: eMouse.containsMouse ? 1.12 : 1.0
                    Behavior on color { ColorAnimation { duration: 220 } }
                    Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutBack } }
                    Text {
                        anchors.centerIn: parent
                        text: modelData.s
                        font.pixelSize: 16; font.bold: true; font.family: Theme.font
                        color: root.current === index ? "#14100a" : Theme.text
                    }
                }
                Text {
                    x: 64; anchors.verticalCenter: parent.verticalCenter
                    text: modelData.t
                    font.pixelSize: 15; font.family: Theme.font
                    font.bold: root.current === index
                    color: root.current === index ? Theme.accentHover : "#c9d6e3"
                    opacity: root.expanded ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: root.expanded ? 260 : 120 } }
                }
                MouseArea {
                    id: eMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.selected(index)
                }
            }
        }
    }

    // Fußbereich: pulsierende Anzeige bei laufendem Test
    Item {
        x: 0; width: parent.width; height: 60
        anchors.bottom: parent.bottom
        Rectangle {
            id: dot
            x: 30; anchors.verticalCenter: parent.verticalCenter
            width: 12; height: 12; radius: 6
            color: bench.running ? Theme.accent : Theme.ok
            SequentialAnimation on opacity {
                running: bench.running
                loops: Animation.Infinite
                NumberAnimation { to: 0.25; duration: 700; easing.type: Easing.InOutSine }
                NumberAnimation { to: 1.0; duration: 700; easing.type: Easing.InOutSine }
                onRunningChanged: if (!running) dot.opacity = 1
            }
        }
        Text {
            x: 54; anchors.verticalCenter: parent.verticalCenter
            width: parent.width - 64
            text: bench.running ? bench.status : "Bereit"
            elide: Text.ElideRight
            color: Theme.muted; font.pixelSize: 12; font.family: Theme.font
            opacity: root.expanded ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 180 } }
        }
    }
}
