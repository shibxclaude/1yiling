import QtQuick 2.12
import "."

// 云台摇杆：方向决定指令，推得越远转得越快，松手即停
Rectangle {
    id: root
    property real channel: 0
    readonly property var commands: ["RIGHT", "RIGHT_DOWN", "DOWN", "LEFT_DOWN", "LEFT", "LEFT_UP", "UP", "RIGHT_UP"]
    readonly property var names: ["向右", "向右下", "向下", "向左下", "向左", "向左上", "向上", "向右上"]
    readonly property string direction: { var i = commands.indexOf(app.ptz.active); return i < 0 ? "" : names[i] }
    readonly property real reach: width / 2 - knob.width / 2 - 8
    width: 208
    height: 208
    radius: width / 2
    color: Theme.surface
    border.width: 1
    border.color: Theme.borderStrong
    opacity: enabled ? 1 : 0.5
    onEnabledChanged: if (!enabled) app.ptz.release()
    Repeater {
        model: 4
        Icon {
            size: 20
            name: "arrow"
            rotation: index * 90
            color: Theme.textMuted
            x: root.width / 2 - 10 + Math.sin(index * Math.PI / 2) * (root.width / 2 - 18)
            y: root.height / 2 - 10 - Math.cos(index * Math.PI / 2) * (root.height / 2 - 18)
        }
    }
    Rectangle {
        id: knob
        property real dx: 0
        property real dy: 0
        x: root.width / 2 - width / 2 + dx
        y: root.height / 2 - height / 2 + dy
        width: 80
        height: 80
        radius: 40
        color: Theme.primary
    }
    MouseArea {
        anchors.fill: parent
        preventStealing: true
        Accessible.name: "云台摇杆，按住拖动"
        function follow(m) {
            var x = m.x - root.width / 2, y = m.y - root.height / 2, d = Math.sqrt(x * x + y * y)
            var k = d > root.reach ? root.reach / d : 1
            knob.dx = x * k
            knob.dy = y * k
            var push = Math.min(1, d / root.reach)
            if (push < 0.25) {
                app.ptz.release()
                return
            }
            app.ptz.speed = Math.max(1, Math.round(push * 7))
            app.ptz.press(root.channel, root.commands[(Math.round(Math.atan2(y, x) / (Math.PI / 4)) + 8) % 8])
        }
        function end() {
            knob.dx = 0
            knob.dy = 0
            app.ptz.release()
        }
        onPressed: follow(mouse)
        onPositionChanged: if (pressed) follow(mouse)
        onReleased: end()
        onCanceled: end()
    }
}
