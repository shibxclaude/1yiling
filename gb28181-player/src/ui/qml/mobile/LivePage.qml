import QtQuick 2.12
import "../parts"

Rectangle {
    id: root
    readonly property var wall: app.live
    readonly property var current: wall.current
    readonly property bool canMove: app.canControl && current.playing
    signal full()
    color: Theme.bg
    Rectangle {
        id: head
        width: parent.width
        height: 60
        color: Theme.shell
        GButton { id: back; x: 4; anchors.verticalCenter: parent.verticalCenter; width: 44; height: 44; flat: true; Accessible.name: "返回设备"; onClicked: app.page = "devices"; Icon { anchors.centerIn: parent; name: "back" } }
        Text { anchors { left: back.right; right: split.left; rightMargin: 12; verticalCenter: parent.verticalCenter } elide: Text.ElideRight; text: root.current.channelId ? root.current.name : "播放"; color: Theme.text; font { pixelSize: 18; weight: Font.DemiBold } }
        GButton { id: split; anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter } height: 44; text: root.wall.size === 1 ? "4 分屏" : "单画面"; onClicked: root.wall.size = root.wall.size === 1 ? 4 : 1 }
    }
    Rectangle {
        id: view
        anchors.top: head.bottom
        width: parent.width
        height: Math.min(width * 9 / 16, parent.height * 0.4)
        color: Theme.video
        WallView { anchors.fill: parent; wall: root.wall; selectable: true; gap: 2; overlayName: root.wall.size > 1; emptyText: "从设备列表选择" }
    }
    Row {
        id: tools
        anchors.top: view.bottom
        Repeater {
            model: [["抓图", function() { app.snapshot(root.current) }], [app.muted ? "打开声音" : "关闭声音", function() { app.muted = !app.muted }], ["停止", function() { root.wall.assign(root.wall.selected, 0) }], ["全屏", function() { root.full() }]]
            GButton { width: root.width / 4; height: 52; flat: true; enabled: index === 1 || root.current.channelId !== 0; text: modelData[0]; onClicked: modelData[1]() }
        }
    }
    Rectangle { anchors.top: tools.bottom; width: parent.width; height: 1; color: Theme.border }
    Item {
        anchors { top: tools.bottom; bottom: parent.bottom; left: parent.left; right: parent.right; margins: 12 }
        readonly property int free: Math.max(0, height - hint.height - stick.height - lens.height) / 4
        Text { id: hint; y: parent.free; width: parent.width; horizontalAlignment: Text.AlignHCenter; font.pixelSize: Theme.textM; color: Theme.textMuted; text: !app.canControl ? "当前账号只能观看，不能控制云台" : stick.direction ? "正在" + stick.direction + "转动" : "拖动摇杆控制云台，松手即停" }
        Joystick { id: stick; anchors.horizontalCenter: parent.horizontalCenter; y: hint.y + hint.height + parent.free; width: Math.min(208, parent.height - 150); height: width; channel: root.current.channelId; enabled: root.canMove }
        Row {
            id: lens
            y: stick.y + stick.height + parent.free
            width: parent.width
            spacing: 12
            enabled: root.canMove
            Repeater {
                model: [["变倍", ["小", "ZOOM_OUT"], ["大", "ZOOM_IN"]], ["聚焦", ["近", "FOCUS_NEAR"], ["远", "FOCUS_FAR"]], ["光圈", ["小", "IRIS_CLOSE"], ["大", "IRIS_OPEN"]]]
                Column {
                    width: (lens.width - 24) / 3
                    spacing: 4
                    Text { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: modelData[0]; color: Theme.textMuted; font.pixelSize: Theme.textM }
                    LensRow { width: parent.width; channel: root.current.channelId; buttonWidth: (width - 4) / 2; buttonHeight: 48; less: modelData[1]; more: modelData[2] }
                }
            }
        }
    }
}
