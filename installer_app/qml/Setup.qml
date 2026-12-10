import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

Window {
    id: win
    width: 780
    height: 500
    visible: true
    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"
    title: inst.uninstallMode ? "Butchies Hardware Test Studio AI deinstallieren" : "Butchies Hardware Test Studio AI installieren"

    readonly property color bg: "#0f1419"
    readonly property color panel: "#171e26"
    readonly property color border: "#2a3646"
    readonly property color text: "#e6edf3"
    readonly property color muted: "#9fb0c3"
    readonly property color accent: "#f5a524"
    readonly property color bad: "#ff6b6b"
    readonly property string fontName: "Segoe UI"

    // 0 Willkommen, 1 Optionen, 2 Läuft, 3 Fertig, 4 Fehler
    property int page: 0
    property string errorText: ""
    property bool leaving: false

    Component.onCompleted: { if (inst.uninstallMode) page = 0 }

    Connections {
        target: inst
        function onFinished(ok, message) {
            if (ok) page = 3
            else { errorText = message; page = 4 }
        }
    }

    Rectangle {
        id: frame
        anchors.fill: parent
        radius: 16
        color: win.bg
        border.color: win.border
        clip: true
        opacity: 0
        scale: 0.96
        Component.onCompleted: intro.start()
        ParallelAnimation {
            id: intro
            NumberAnimation { target: frame; property: "opacity"; to: 1; duration: 450; easing.type: Easing.OutCubic }
            NumberAnimation { target: frame; property: "scale"; to: 1; duration: 450; easing.type: Easing.OutBack }
        }

        // schwebende Lichtflecken im Hintergrund
        Repeater {
            model: 3
            delegate: Rectangle {
                width: 320 + index * 60; height: width; radius: width / 2
                color: index === 1 ? "#1b2a3a" : "#2a2113"
                opacity: 0.55
                x: [ -80, 420, 160 ][index]
                y: [ -100, 200, 330 ][index]
                SequentialAnimation on x {
                    loops: Animation.Infinite
                    NumberAnimation { to: [ -20, 360, 220 ][index]; duration: 7000 + index * 1500; easing.type: Easing.InOutSine }
                    NumberAnimation { to: [ -80, 420, 160 ][index]; duration: 7000 + index * 1500; easing.type: Easing.InOutSine }
                }
                SequentialAnimation on y {
                    loops: Animation.Infinite
                    NumberAnimation { to: [ -40, 260, 280 ][index]; duration: 9000 + index * 1000; easing.type: Easing.InOutSine }
                    NumberAnimation { to: [ -100, 200, 330 ][index]; duration: 9000 + index * 1000; easing.type: Easing.InOutSine }
                }
            }
        }

        // Fenster verschieben
        MouseArea {
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: 56
            onPressed: win.startSystemMove()
        }
        Text {
            text: "✕"
            color: closeArea.containsMouse ? win.bad : win.muted
            font.pixelSize: 18
            anchors { top: parent.top; right: parent.right; margins: 16 }
            MouseArea { id: closeArea; anchors.fill: parent; anchors.margins: -8; hoverEnabled: true
                        enabled: win.page !== 2; onClicked: Qt.quit() }
            Behavior on color { ColorAnimation { duration: 150 } }
        }

        // Logo: drehender Ring mit pulsierendem Kern
        Item {
            id: logo
            x: 56; y: 52
            width: 84; height: 84
            Canvas {
                id: ring
                anchors.fill: parent
                onPaint: {
                    var c = getContext("2d"); c.reset(); c.lineWidth = 5; c.lineCap = "round"
                    c.strokeStyle = win.accent; c.beginPath(); c.arc(42, 42, 36, 0, Math.PI * 1.45); c.stroke()
                    c.strokeStyle = "#2a3646"; c.beginPath(); c.arc(42, 42, 36, Math.PI * 1.55, Math.PI * 2); c.stroke()
                }
                RotationAnimator on rotation { from: 0; to: 360; duration: win.page === 2 ? 1100 : 4200; loops: Animation.Infinite }
            }
            Rectangle {
                anchors.centerIn: parent
                width: 34; height: 34; radius: 9
                color: win.accent
                SequentialAnimation on scale {
                    loops: Animation.Infinite
                    NumberAnimation { to: 1.12; duration: 900; easing.type: Easing.InOutSine }
                    NumberAnimation { to: 0.92; duration: 900; easing.type: Easing.InOutSine }
                }
                Text { anchors.centerIn: parent; text: "B"; font.pixelSize: 20; font.bold: true; color: win.bg; font.family: win.fontName }
            }
        }
        Column {
            x: 160; y: 62
            spacing: 2
            Text { text: "Butchies"; color: win.accent; font.pixelSize: 14; font.bold: true; font.letterSpacing: 2; font.family: win.fontName }
            Text { text: "Hardware Test Studio AI"; color: win.text; font.pixelSize: 26; font.bold: true; font.family: win.fontName }
            Text { text: inst.uninstallMode ? "Deinstallation" : "Installation · Version " + inst.version; color: win.muted; font.pixelSize: 13; font.family: win.fontName }
        }

        // Seiten
        Item {
            id: pages
            x: 56; y: 168
            width: parent.width - 112
            height: parent.height - 168 - 40

            component PageBase: Item {
                property int idx
                anchors.fill: parent
                visible: opacity > 0.01
                opacity: win.page === idx ? 1 : 0
                x: win.page === idx ? 0 : (win.page > idx ? -60 : 60)
                Behavior on opacity { NumberAnimation { duration: 380; easing.type: Easing.OutCubic } }
                Behavior on x { NumberAnimation { duration: 380; easing.type: Easing.OutCubic } }
            }
            component Btn: Rectangle {
                id: b
                property string label
                property bool primary: true
                signal clicked
                width: Math.max(150, t.implicitWidth + 44); height: 44; radius: 10
                color: primary ? (m.containsMouse ? "#ffc65c" : win.accent) : (m.containsMouse ? "#202a35" : "transparent")
                border.color: primary ? "transparent" : win.border
                scale: m.pressed ? 0.96 : (m.containsMouse ? 1.04 : 1)
                Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                Behavior on color { ColorAnimation { duration: 150 } }
                Text { id: t; anchors.centerIn: parent; text: b.label; font.pixelSize: 15; font.bold: true
                       color: b.primary ? win.bg : win.text; font.family: win.fontName }
                MouseArea { id: m; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: b.clicked() }
            }

            // 0 – Willkommen
            PageBase {
                idx: 0
                Column {
                    spacing: 12
                    Text {
                        width: pages.width; wrapMode: Text.WordWrap; color: win.muted; font.pixelSize: 15; lineHeight: 1.3; font.family: win.fontName
                        text: inst.uninstallMode
                              ? "Das Programm wird von diesem Computer entfernt. Deine gespeicherten Ergebnisse und Protokolle bleiben im Datenordner erhalten."
                              : "Das Programm testet CPU, alle Grafikkarten, Arbeitsspeicher und Laufwerke, prüft die Stabilität und wertet die Windows-Fehlerprotokolle mit KI aus. Alles auf Deutsch, alles in einem Paket."
                    }
                    Repeater {
                        model: inst.uninstallMode ? [] : [ "CPU- und Grafikkarten-Benchmark (beide Grafikkarten komplett)", "Stabilitätstest mit Live-Overlay", "KI-Analyse der Windows-Fehlerprotokolle", "Ergebnisse in einer lokalen Datenbank" ]
                        delegate: Row {
                            spacing: 10
                            opacity: 0; x: 20
                            Component.onCompleted: reveal.start()
                            SequentialAnimation {
                                id: reveal
                                PauseAnimation { duration: 500 + index * 160 }
                                ParallelAnimation {
                                    NumberAnimation { target: parent; property: "opacity"; to: 1; duration: 400 }
                                    NumberAnimation { target: parent; property: "x"; to: 0; duration: 400; easing.type: Easing.OutCubic }
                                }
                            }
                            Text { text: "✓"; color: win.accent; font.pixelSize: 15; font.bold: true }
                            Text { text: modelData; color: win.text; font.pixelSize: 14; font.family: win.fontName }
                        }
                    }
                }
                Btn {
                    anchors { right: parent.right; bottom: parent.bottom }
                    label: inst.uninstallMode ? "Deinstallieren" : "Weiter"
                    onClicked: {
                        if (inst.uninstallMode) { win.page = 2; inst.start() }
                        else win.page = 1
                    }
                }
                Text {
                    visible: !inst.uninstallMode && !inst.payloadFound
                    anchors { left: parent.left; bottom: parent.bottom }
                    text: "Hinweis: In dieser Setup-Datei fehlen die Programmdaten."
                    color: win.bad; font.pixelSize: 12; font.family: win.fontName
                }
            }

            // 1 – Optionen
            PageBase {
                idx: 1
                Column {
                    spacing: 10
                    width: parent.width
                    Text { text: "Zielordner"; color: win.muted; font.pixelSize: 13; font.family: win.fontName }
                    TextField {
                        width: parent.width
                        text: inst.installDir
                        color: win.text; font.pixelSize: 14; selectByMouse: true
                        background: Rectangle { radius: 8; color: "#0b1015"; border.color: parent.activeFocus ? win.accent : win.border }
                        onTextEdited: inst.installDir = text
                    }
                    CheckBox {
                        id: deskBox
                        text: "Verknüpfung auf dem Desktop anlegen"
                        checked: inst.desktopShortcut
                        onToggled: inst.desktopShortcut = checked
                        contentItem: Text { text: deskBox.text; color: win.text; font.pixelSize: 14; font.family: win.fontName
                                            leftPadding: deskBox.indicator.width + 10; verticalAlignment: Text.AlignVCenter }
                    }
                    Text {
                        width: parent.width; wrapMode: Text.WordWrap; color: win.muted; font.pixelSize: 12; font.family: win.fontName
                        text: "Das Programm braucht Administratorrechte (Sensoren, Ereignisprotokolle, Laufwerkstests). Etwa 300 MB Speicherplatz."
                    }
                    Text {
                        visible: !inst.dirLooksValid(inst.installDir)
                        text: "Bitte einen vollständigen Pfad wie C:\\Programme\\… angeben."
                        color: win.bad; font.pixelSize: 12; font.family: win.fontName
                    }
                }
                Btn { anchors { left: parent.left; bottom: parent.bottom } label: "Zurück"; primary: false; onClicked: win.page = 0 }
                Btn {
                    anchors { right: parent.right; bottom: parent.bottom }
                    label: "Installieren"
                    opacity: inst.dirLooksValid(inst.installDir) ? 1 : 0.4
                    onClicked: if (inst.dirLooksValid(inst.installDir)) { win.page = 2; inst.start() }
                }
            }

            // 2 – Läuft
            PageBase {
                idx: 2
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    spacing: 14
                    Text { text: inst.status; color: win.text; font.pixelSize: 16; font.family: win.fontName }
                    Rectangle {
                        width: parent.width; height: 14; radius: 7; color: "#1d2630"; clip: true
                        Rectangle {
                            id: fill
                            height: parent.height; radius: 7
                            width: parent.width * inst.progress
                            color: win.accent
                            Behavior on width { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }
                            // wandernder Glanz
                            Rectangle {
                                width: 90; height: parent.height; radius: 7
                                gradient: Gradient {
                                    orientation: Gradient.Horizontal
                                    GradientStop { position: 0; color: "#00ffffff" }
                                    GradientStop { position: 0.5; color: "#88ffffff" }
                                    GradientStop { position: 1; color: "#00ffffff" }
                                }
                                NumberAnimation on x { from: -90; to: Math.max(90, fill.width); duration: 1300; loops: Animation.Infinite }
                            }
                        }
                    }
                    Text { text: Math.round(inst.progress * 100) + " %"; color: win.muted; font.pixelSize: 13; font.family: win.fontName }
                }
            }

            // 3 – Fertig
            PageBase {
                idx: 3
                Item {
                    id: doneIcon
                    width: 64; height: 64
                    property real t: 0
                    onVisibleChanged: if (visible && win.page === 3) { t = 0; drawAnim.restart() }
                    NumberAnimation { id: drawAnim; target: doneIcon; property: "t"; from: 0; to: 1; duration: 900; easing.type: Easing.OutCubic }
                    onTChanged: check.requestPaint()
                    Canvas {
                        id: check
                        anchors.fill: parent
                        onPaint: {
                            var c = getContext("2d"); c.reset(); var t = doneIcon.t
                            c.lineWidth = 5; c.lineCap = "round"; c.lineJoin = "round"; c.strokeStyle = win.accent
                            c.beginPath(); c.arc(32, 32, 28, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * Math.min(1, t * 1.4)); c.stroke()
                            if (t > 0.45) {
                                var k = Math.min(1, (t - 0.45) / 0.55)
                                c.beginPath(); c.moveTo(19, 33)
                                var mx = 28, my = 42
                                if (k < 0.4) c.lineTo(19 + (mx - 19) * k / 0.4, 33 + (my - 33) * k / 0.4)
                                else { c.lineTo(mx, my); var j = (k - 0.4) / 0.6; c.lineTo(mx + (46 - mx) * j, my + (23 - my) * j) }
                                c.stroke()
                            }
                        }
                    }
                }
                Column {
                    x: 84; y: 4
                    spacing: 6
                    Text { text: inst.uninstallMode ? "Das Programm wurde entfernt." : "Installation abgeschlossen."
                           color: win.text; font.pixelSize: 20; font.bold: true; font.family: win.fontName }
                    Text { visible: !inst.uninstallMode; text: "Starte es über den Desktop oder das Startmenü."
                           color: win.muted; font.pixelSize: 14; font.family: win.fontName }
                }
                Btn {
                    anchors { right: parent.right; bottom: parent.bottom }
                    label: inst.uninstallMode ? "Schließen" : "Programm starten"
                    onClicked: { if (!inst.uninstallMode) inst.launchApp(); Qt.quit() }
                }
                Btn {
                    visible: !inst.uninstallMode
                    anchors { left: parent.left; bottom: parent.bottom }
                    label: "Schließen"; primary: false
                    onClicked: Qt.quit()
                }
            }

            // 4 – Fehler
            PageBase {
                idx: 4
                Column {
                    spacing: 8; width: parent.width
                    Text { text: "Das hat leider nicht geklappt."; color: win.bad; font.pixelSize: 20; font.bold: true; font.family: win.fontName }
                    Text { width: parent.width; wrapMode: Text.WordWrap; text: win.errorText; color: win.text; font.pixelSize: 14; font.family: win.fontName }
                }
                Btn { anchors { right: parent.right; bottom: parent.bottom } label: "Schließen"; onClicked: Qt.quit() }
            }
        }
    }
}
