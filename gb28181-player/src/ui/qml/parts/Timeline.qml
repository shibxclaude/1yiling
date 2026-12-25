import QtQuick 2.12
import "."

// 一天的录像时间轴，按下或拖动选择时间
Column {
    id: root
    property int barHeight: 40
    property int step: 4
    readonly property var pb: app.playback
    property int dragging: -1
    function clock(s) { return ("0" + Math.floor(s / 3600)).slice(-2) + ":" + ("0" + Math.floor(s / 60) % 60).slice(-2) + ":" + ("0" + s % 60).slice(-2) }
    readonly property string time: clock(dragging >= 0 ? dragging : pb.second)
    spacing: 4
    Rectangle {
        id: bar
        width: root.width
        height: root.barHeight
        radius: Theme.radiusS
        color: Theme.bg
        clip: true
        activeFocusOnTab: true
        border.width: activeFocus ? 2 : 0
        border.color: Theme.primary
        Accessible.role: Accessible.Slider
        Accessible.name: "回放时间"
        Keys.onLeftPressed: root.pb.seek(root.pb.second - 60)
        Keys.onRightPressed: root.pb.seek(root.pb.second + 60)
        Repeater {
            model: root.pb.segments
            Rectangle {
                x: modelData.start / 86400 * bar.width
                width: Math.max(1, (modelData.end - modelData.start) / 86400 * bar.width)
                height: bar.height
                color: Theme.segment
            }
        }
        Rectangle { x: (root.dragging >= 0 ? root.dragging : root.pb.second) / 86400 * (bar.width - width); width: 3; height: bar.height; color: Theme.text }
        MouseArea {
            anchors.fill: parent
            enabled: root.pb.segments.length > 0
            preventStealing: true
            function at(x) { return Math.round(Math.max(0, Math.min(1, x / width)) * 86399) }
            onPressed: { bar.forceActiveFocus(); root.dragging = at(mouse.x) }
            onPositionChanged: if (pressed) root.dragging = at(mouse.x)
            onReleased: { root.pb.seek(root.dragging); root.dragging = -1 }
            onCanceled: root.dragging = -1
        }
    }
    Item {
        width: root.width
        height: 16
        Repeater {
            model: 24 / root.step + 1
            Text {
                text: ("0" + index * root.step).slice(-2) + ":00"
                x: index * root.step / 24 * root.width - (index === 0 ? 0 : index * root.step === 24 ? width : width / 2)
                color: Theme.textMuted
                font.pixelSize: Theme.textS
            }
        }
    }
}
