import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "."

Rectangle {
    id: root
    height: 52
    color: Theme.shell
    Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.border }
    Row {
        anchors { left: parent.left; leftMargin: 16; verticalCenter: parent.verticalCenter }
        spacing: 4
        Text { text: "视频播放器"; color: Theme.text; font { pixelSize: Theme.textL; weight: Font.DemiBold } anchors.verticalCenter: parent.verticalCenter; rightPadding: 20 }
        Repeater {
            model: [{ id: "live", text: "实时预览" }, { id: "playback", text: "录像回放" }, { id: "cruise", text: "轮巡" }]
            T.Button {
                id: tab
                readonly property bool on: app.page === modelData.id || (modelData.id === "cruise" && app.page === "cruiseEdit")
                width: Math.ceil(t.implicitWidth) + 28
                height: 36
                hoverEnabled: true
                focusPolicy: Qt.StrongFocus
                onClicked: app.page = modelData.id
                contentItem: Text { id: t; text: modelData.text; color: tab.on ? Theme.primary : tab.hovered ? Theme.text : Theme.textMuted; font { pixelSize: Theme.textM; weight: tab.on ? Font.DemiBold : Font.Normal } horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { radius: Theme.radiusS; color: tab.on ? Theme.selected : tab.hovered ? Theme.hover : "transparent"; border.width: tab.visualFocus ? 2 : 0; border.color: Theme.primary }
            }
        }
    }
    Row {
        anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
        spacing: 12
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: !app.connected && app.devicesLoaded ? "与平台的连接已中断，正在重连" : app.devicesLoaded ? "在线设备 " + app.onlineCount + " / " + app.devices.length : ""
            color: !app.connected && app.devicesLoaded ? Theme.warning : Theme.textMuted
            font.pixelSize: Theme.textM
        }
        GButton { flat: true; text: "设置"; textColor: app.page === "settings" ? Theme.primary : Theme.text; onClicked: app.page = "settings" }
    }
}
