import QtQuick 2.12
import QtQuick.Layouts 1.12
import "../parts"

Rectangle {
    id: root
    property bool wide: false ///< 全屏时只显示画面
    signal toggleWide()
    readonly property var wall: app.live
    readonly property var current: wall.current
    readonly property bool canMove: app.canControl && current.playing
    color: Theme.bg
    RowLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            visible: !root.wide
            Layout.preferredWidth: 264
            Layout.fillHeight: true
            color: Theme.surface
            GField { id: search; x: 12; y: 12; width: parent.width - 32 - refresh.width; fieldHeight: 36; input.placeholderText: "查找设备或通道" }
            GButton { id: refresh; anchors { right: parent.right; rightMargin: 12 } y: 12; text: "刷新"; onClicked: app.refreshDevices() }
            DeviceTree {
                anchors { left: parent.left; leftMargin: 12; right: parent.right; rightMargin: 2; top: search.bottom; topMargin: 12; bottom: parent.bottom; bottomMargin: 8 }
                query: search.text
                draggable: true
                currentId: root.current.channelId
                playingIds: {
                    var m = {}, n = root.wall.playing // 播放数变化时重新计算
                    root.wall.shown.forEach(function(i) { var t = root.wall.tiles[i]; if (t.playing) m[t.channelId] = true })
                    return m
                }
                onActivated: root.wall.place(channel)
            }
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.border }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: root.wide ? 0 : 12
            Layout.topMargin: root.wide ? 0 : 8
            spacing: 8
            RowLayout {
                visible: !root.wide
                Layout.fillWidth: true
                spacing: 12
                GSegment { options: [{ text: "单画面", value: 1 }, { text: "4 分屏", value: 4 }, { text: "9 分屏", value: 9 }, { text: "16 分屏", value: 16 }]; value: root.wall.size; onPicked: root.wall.size = value }
                Item { Layout.fillWidth: true }
                Text { text: "正在播放 " + root.wall.playing + " 路"; color: Theme.textMuted; font.pixelSize: Theme.textS }
                GButton { text: "全部停止"; onClicked: root.wall.clear() }
            }
            WallView { Layout.fillWidth: true; Layout.fillHeight: true; wall: root.wall; selectable: true }
        }
        Rectangle {
            visible: !root.wide
            Layout.preferredWidth: 232
            Layout.fillHeight: true
            color: Theme.surface
            Rectangle { width: 1; height: parent.height; color: Theme.border }
            Column {
                x: 16
                y: 16
                width: 200
                spacing: 20
                Column {
                    width: parent.width
                    Text { text: "云台"; color: Theme.text; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        color: Theme.textMuted
                        font.pixelSize: Theme.textM
                        text: !app.canControl ? "当前账号只能观看" : root.current.channelId === 0 ? "先选中一个画面" : root.current.name
                    }
                }
                PtzPad { channel: root.current.channelId; enabled: root.canMove }
                Column {
                    width: parent.width
                    spacing: 4
                    Item {
                        width: parent.width
                        height: 20
                        Text { text: "转动速度"; color: Theme.text; font.pixelSize: Theme.textM }
                        Text { anchors.right: parent.right; text: app.ptz.speed; color: Theme.text; font.pixelSize: Theme.textM }
                    }
                    GSlider { width: parent.width; from: 1; to: 7; stepSize: 1; snapMode: GSlider.SnapAlways; enabled: app.canControl; value: app.ptz.speed; onMoved: app.ptz.speed = value; Accessible.name: "转动速度" }
                }
                Column {
                    width: parent.width
                    spacing: 8
                    enabled: root.canMove
                    LensRow { width: parent.width; channel: root.current.channelId; label: "变倍"; less: ["缩小", "ZOOM_OUT"]; more: ["放大", "ZOOM_IN"] }
                    LensRow { width: parent.width; channel: root.current.channelId; label: "聚焦"; less: ["近", "FOCUS_NEAR"]; more: ["远", "FOCUS_FAR"] }
                    LensRow { width: parent.width; channel: root.current.channelId; label: "光圈"; less: ["关小", "IRIS_CLOSE"]; more: ["开大", "IRIS_OPEN"] }
                }
            }
            Column {
                anchors { left: parent.left; leftMargin: 16; bottom: parent.bottom; bottomMargin: 16 }
                width: 200
                spacing: 8
                GButton { width: parent.width; height: 40; text: app.muted ? "打开声音" : "关闭声音"; onClicked: app.muted = !app.muted }
                Row {
                    spacing: 8
                    GButton { width: 96; height: 40; text: "抓图"; enabled: root.current.playing; onClicked: app.snapshot(root.current) }
                    GButton { width: 96; height: 40; text: "全屏"; onClicked: root.toggleWide() }
                }
            }
        }
    }
}
