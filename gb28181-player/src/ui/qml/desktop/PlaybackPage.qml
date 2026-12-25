import QtQuick 2.12
import QtQuick.Layouts 1.12
import "../parts"

Rectangle {
    id: root
    property bool wide: false
    signal toggleWide()
    readonly property var pb: app.playback
    color: Theme.bg
    RowLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            visible: !root.wide
            Layout.preferredWidth: 264
            Layout.fillHeight: true
            color: Theme.surface
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.border }
            DateField { id: date; x: 12; y: 16; width: parent.width - 24 }
            GField { id: search; x: 12; anchors.top: date.bottom; anchors.topMargin: 12; width: parent.width - 24; fieldHeight: 36; input.placeholderText: "查找设备或通道" }
            DeviceTree {
                anchors { left: parent.left; leftMargin: 12; right: parent.right; rightMargin: 2; top: search.bottom; topMargin: 12; bottom: parent.bottom; bottomMargin: 8 }
                query: search.text
                currentId: root.pb.channel
                onActivated: root.pb.open(channel)
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: root.wide ? 0 : 12
            spacing: 16
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                VideoTile { anchors.fill: parent; tile: root.pb.tile; selectable: false; showBar: false; emptyText: "从左侧选择通道，再在时间轴上选择时间" }
                Rectangle {
                    visible: root.pb.channel > 0
                    x: 16
                    y: 12
                    width: osd.implicitWidth + 16
                    height: 26
                    radius: Theme.radiusS
                    color: Theme.video
                    Text { id: osd; anchors.centerIn: parent; text: root.pb.tile.name + "  " + root.pb.date + " " + line.time; color: Theme.text; font.pixelSize: Theme.textM }
                }
                Column {
                    anchors.centerIn: parent
                    visible: root.pb.channel > 0 && !root.pb.running
                    spacing: 12
                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: root.pb.loading ? "正在查询录像" : root.pb.note ? root.pb.note : "点“播放”从头看，或在时间轴上选择时间"; color: Theme.text; font.pixelSize: Theme.textL }
                    GButton { anchors.horizontalCenter: parent.horizontalCenter; primary: true; height: 40; visible: !root.pb.loading && root.pb.segments.length > 0 && root.pb.note !== ""; text: "跳到下一段录像"; onClicked: root.pb.nextSegment() }
                }
            }
            RowLayout {
                visible: !root.wide
                Layout.fillWidth: true
                spacing: 24
                GButton { Layout.preferredWidth: 88; Layout.preferredHeight: 44; primary: true; enabled: root.pb.segments.length > 0; text: root.pb.running && !root.pb.paused ? "暂停" : "播放"; onClicked: root.pb.toggle() }
                Text { text: line.time; color: Theme.text; font { pixelSize: Theme.textXl; weight: Font.DemiBold } }
                GSegment { enabled: root.pb.running && !root.pb.paused; opacity: enabled ? 1 : 0.5; options: [{ text: "0.5 倍", value: 0.5 }, { text: "1 倍", value: 1 }, { text: "2 倍", value: 2 }, { text: "4 倍", value: 4 }]; value: root.pb.speed; onPicked: root.pb.speed = value }
                Item { Layout.fillWidth: true }
                Row {
                    spacing: 8
                    GButton { text: app.muted ? "打开声音" : "关闭声音"; onClicked: app.muted = !app.muted }
                    GButton { text: "抓图"; enabled: root.pb.tile.playing; onClicked: app.snapshot(root.pb.tile) }
                    GButton { text: "全屏"; onClicked: root.toggleWide() }
                }
            }
            Rectangle {
                visible: !root.wide
                Layout.fillWidth: true
                Layout.preferredHeight: line.height + 24
                radius: Theme.radiusS
                color: Theme.surface
                Timeline { id: line; x: 16; y: 12; width: parent.width - 32 }
            }
        }
    }
}
