import QtQuick
import HTS
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1360
    height: 860
    minimumWidth: 1000
    minimumHeight: 640
    visible: true
    title: "Butchies Hardware Test Studio AI"
    color: Theme.bg

    readonly property var pages: [
        { url: "pages/DashboardPage.qml", props: {} },
        { url: "pages/TestPage.qml", props: { mode: "cpu", groups: ["System", "CPU"], heading: "CPU-Benchmark",
            sub: "Einzelkern, alle Kerne, Kompression und Temperaturen unter Volllast.", minutes: false } },
        { url: "pages/TestPage.qml", props: { mode: "gpu", groups: ["System", "GPU"], heading: "Grafikkarten",
            sub: "Jede Grafikkarte wird einzeln komplett getestet, danach laufen alle gleichzeitig.", minutes: false } },
        { url: "pages/TestPage.qml", props: { mode: "speicher", groups: ["System", "Speicher"], heading: "Speicher & Laufwerke",
            sub: "Arbeitsspeicher auf Fehler prüfen, Durchsatz messen, Systemlaufwerk testen.", minutes: false } },
        { url: "pages/TestPage.qml", props: { mode: "stabil", groups: ["System", "Stabilität"], heading: "Stabilitätstest",
            sub: "CPU, RAM, Laufwerk und alle Grafikkarten gleichzeitig unter Dauerlast, mit Fehlerprüfung.", minutes: true } },
        { url: "pages/LogsPage.qml", props: {} },
        { url: "pages/HistoryPage.qml", props: {} },
        { url: "pages/SettingsPage.qml", props: {} }
    ]

    Overlay { id: overlayWin }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        SideMenu {
            id: menu
            objectName: "menu"
            Layout.fillHeight: true
            onSelected: function (i) {
                if (i === menu.current) return
                menu.current = i
                stack.replace(win.pages[i].url, win.pages[i].props)
            }
        }

        StackView {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            initialItem: Qt.resolvedUrl("pages/DashboardPage.qml")

            replaceEnter: Transition {
                ParallelAnimation {
                    NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 260 }
                    NumberAnimation { property: "x"; from: 48; to: 0; duration: 340; easing.type: Easing.OutCubic }
                }
            }
            replaceExit: Transition {
                NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 }
            }
        }
    }
}
