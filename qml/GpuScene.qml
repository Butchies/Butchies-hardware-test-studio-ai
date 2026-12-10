import QtQuick
import QtQuick.Window

// 3D-Test (nur im Kindprozess): rechnet eine aufwendige Szene im Fragment-Shader der gewählten Grafikkarte.
Window {
    id: win
    width: 1280
    height: 720
    visible: true
    title: "3D-Test"
    flags: Qt.Window | Qt.WindowTitleHint

    property real t: 0
    NumberAnimation on t { from: 0; to: 100000; duration: 100000 * 1000; running: true; loops: Animation.Infinite }

    ShaderEffect {
        anchors.fill: parent
        property real time: win.t
        property real mode: scene.mode
        property real load: scene.load
        fragmentShader: "qrc:/HTS/shaders/scene.frag.qsb"
    }

    onFrameSwapped: scene.frame()
    Component.onCompleted: scene.start()
}
