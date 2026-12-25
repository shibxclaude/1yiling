import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "."

// 八方向加停止。按住转动，松开即停。
Grid {
    id: root
    property real channel: 0
    property int cell: 64
    columns: 3
    spacing: 4
    Repeater {
        model: [["LEFT_UP", -45, "左上"], ["UP", 0, "向上"], ["RIGHT_UP", 45, "右上"], ["LEFT", -90, "向左"], ["STOP", 0, "停止"], ["RIGHT", 90, "向右"],
            ["LEFT_DOWN", -135, "左下"], ["DOWN", 180, "向下"], ["RIGHT_DOWN", 135, "右下"]]
        T.Button {
            id: b
            readonly property bool on: app.ptz.active === modelData[0]
            width: root.cell
            height: root.cell
            hoverEnabled: true
            focusPolicy: Qt.StrongFocus
            Accessible.name: modelData[2]
            onPressed: modelData[0] === "STOP" ? app.ptz.release() : app.ptz.press(root.channel, modelData[0])
            onReleased: app.ptz.release()
            onCanceled: app.ptz.release()
            contentItem: Item { Icon { anchors.centerIn: parent; name: modelData[0] === "STOP" ? "stop" : "arrow"; rotation: modelData[1]; color: b.on ? Theme.primaryInk : b.enabled ? Theme.text : Theme.borderStrong } }
            background: Rectangle { radius: Theme.radiusM; color: b.on ? Theme.primary : b.hovered && b.enabled ? Theme.hover : Theme.raised; border.width: b.visualFocus ? 2 : 1; border.color: b.visualFocus ? Theme.primary : Theme.border }
        }
    }
}
