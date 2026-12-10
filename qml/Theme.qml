pragma Singleton
import QtQuick

QtObject {
    readonly property color bg: "#0f1419"
    readonly property color panel: "#171e26"
    readonly property color sidebar: "#121920"
    readonly property color border: "#2a3646"
    readonly property color text: "#e6edf3"
    readonly property color muted: "#9fb0c3"
    readonly property color accent: "#f5a524"
    readonly property color accentHover: "#ffc65c"
    readonly property color accentSoft: "#2a2113"
    readonly property color ok: "#2dd4bf"
    readonly property color warn: "#f5a524"
    readonly property color bad: "#ff6b6b"
    readonly property string font: "Segoe UI"

    function statusColor(s) {
        if (s === "ok") return ok
        if (s === "warnung") return warn
        if (s === "fehler") return bad
        return accent
    }
    function statusText(s) {
        if (s === "ok") return "In Ordnung"
        if (s === "warnung") return "Hinweis"
        if (s === "fehler") return "Fehler"
        return ""
    }
}
