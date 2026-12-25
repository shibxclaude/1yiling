import QtQuick 2.12
import "../parts"

// 横屏全屏，点画面显示或隐藏按钮
Rectangle {
    id: root
    property var tile
    property bool bars: true
    signal leave()
    color: Theme.video
    onVisibleChanged: if (visible) { bars = true; timer.restart() }
    Timer { id: timer; interval: 4000; onTriggered: root.bars = false }
    VideoTile { anchors.fill: parent; tile: root.visible ? root.tile : null; selectable: false; showBar: false; radius: 0; emptyText: "" }
    MouseArea { anchors.fill: parent; onClicked: { root.bars = !root.bars; timer.restart() } }
    Rectangle {
        visible: root.bars
        width: parent.width
        height: 56
        color: Theme.scrim
        GButton { id: back; x: 24; anchors.verticalCenter: parent.verticalCenter; width: 44; height: 44; flat: true; Accessible.name: "退出全屏"; onClicked: root.leave(); Icon { anchors.centerIn: parent; name: "back" } }
        Text { anchors { left: back.right; leftMargin: 8; right: info.left; rightMargin: 12; verticalCenter: parent.verticalCenter } elide: Text.ElideRight; text: root.tile ? root.tile.name : ""; color: Theme.text; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
        Text { id: info; anchors { right: parent.right; rightMargin: 32; verticalCenter: parent.verticalCenter } text: root.tile ? root.tile.brief : ""; color: Theme.textMuted; font.pixelSize: Theme.textM }
    }
    Rectangle {
        visible: root.bars
        anchors.bottom: parent.bottom
        width: parent.width
        height: 64
        color: Theme.scrim
        Row {
            anchors.centerIn: parent
            spacing: 12
            GButton { width: 96; height: 44; flat: true; text: "抓图"; onClicked: app.snapshot(root.tile) }
            GButton { width: 96; height: 44; flat: true; text: app.muted ? "打开声音" : "关闭声音"; onClicked: app.muted = !app.muted }
        }
    }
}
