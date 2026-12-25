import QtQuick 2.12
import "../parts"

Rectangle {
    id: root
    property bool forPlayback: false ///< 为回放选择通道
    signal chosen(real channel)
    color: Theme.bg
    Rectangle {
        id: head
        width: parent.width
        height: 116
        color: Theme.shell
        Text { id: title; x: 16; y: 14; text: root.forPlayback ? "选择要回放的通道" : "设备"; color: Theme.text; font { pixelSize: Theme.textXl; weight: Font.DemiBold } }
        Text { anchors { left: title.right; leftMargin: 12; baseline: title.baseline } visible: app.devicesLoaded && !root.forPlayback; text: app.connected ? "在线 " + app.onlineCount + " / " + app.devices.length : "连接中断，正在重连"; color: app.connected ? Theme.textMuted : Theme.warning; font.pixelSize: Theme.textM }
        GButton { anchors { right: parent.right; rightMargin: 16 } y: 8; height: 44; text: root.forPlayback ? "取消" : "退出登录"; onClicked: root.forPlayback ? root.chosen(0) : app.logout() }
        GField { id: search; x: 16; y: 60; width: parent.width - 32; fieldHeight: 44; input.placeholderText: "查找设备或通道" }
    }
    DeviceTree { anchors { top: head.bottom; topMargin: 8; bottom: parent.bottom; left: parent.left; right: parent.right; leftMargin: 12; rightMargin: 4 } touch: true; query: search.text; onActivated: root.chosen(channel) }
}
