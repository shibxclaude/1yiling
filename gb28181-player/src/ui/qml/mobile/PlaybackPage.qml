import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "../parts"

Rectangle {
    id: root
    readonly property var pb: app.playback
    signal choose()
    signal full()
    color: Theme.bg
    Rectangle {
        id: head
        width: parent.width
        height: 116
        color: Theme.shell
        Text { x: 16; y: 14; width: parent.width - 48 - pick.width; elide: Text.ElideRight; text: root.pb.channel > 0 ? root.pb.tile.name : "录像回放"; color: Theme.text; font { pixelSize: Theme.textXl; weight: Font.DemiBold } }
        GButton { id: pick; anchors { right: parent.right; rightMargin: 16 } y: 8; height: 44; text: root.pb.channel > 0 ? "更换通道" : "选择通道"; onClicked: root.choose() }
        DateField { x: 16; y: 62; width: parent.width - 32; fieldHeight: 44 }
    }
    Item {
        id: view
        anchors.top: head.bottom
        width: parent.width
        height: Math.min(width * 9 / 16, parent.height * 0.34)
        VideoTile { anchors.fill: parent; tile: root.pb.tile; selectable: false; showBar: false; radius: 0; emptyText: "先选择要看的通道" }
        Column {
            anchors.centerIn: parent
            visible: root.pb.channel > 0 && !root.pb.running
            spacing: 12
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: root.pb.loading ? "正在查询录像" : root.pb.note ? root.pb.note : "点“播放”从头看，或选择一段录像"; color: Theme.text; font.pixelSize: Theme.textM }
            GButton { anchors.horizontalCenter: parent.horizontalCenter; height: 44; primary: true; visible: !root.pb.loading && root.pb.segments.length > 0 && root.pb.note !== ""; text: "跳到下一段录像"; onClicked: root.pb.nextSegment() }
        }
    }
    Column {
        id: body
        anchors { top: view.bottom; left: parent.left; right: parent.right; margins: 16 }
        spacing: 14
        Item {
            width: parent.width
            height: 48
            Text { anchors.verticalCenter: parent.verticalCenter; text: line.time; color: Theme.text; font { pixelSize: 28; weight: Font.DemiBold } }
            Row {
                anchors.right: parent.right
                spacing: 8
                GButton { height: 48; text: "全屏"; enabled: root.pb.tile.playing; onClicked: root.full() }
                GButton { width: 88; height: 48; primary: true; enabled: root.pb.segments.length > 0; text: root.pb.running && !root.pb.paused ? "暂停" : "播放"; onClicked: root.pb.toggle() }
            }
        }
        Timeline { id: line; width: parent.width; barHeight: 48; step: 6 }
        GSegment { width: parent.width; stretch: true; itemHeight: 44; enabled: root.pb.running && !root.pb.paused; opacity: enabled ? 1 : 0.5; options: [{ text: "0.5 倍", value: 0.5 }, { text: "1 倍", value: 1 }, { text: "2 倍", value: 2 }, { text: "4 倍", value: 4 }]; value: root.pb.speed; onPicked: root.pb.speed = value }
        Text { visible: root.pb.segments.length > 0; text: "当天录像"; color: Theme.textMuted; font { pixelSize: Theme.textM; weight: Font.DemiBold } }
    }
    ListView {
        anchors { top: body.bottom; topMargin: 4; left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 16; rightMargin: 16 }
        clip: true
        model: root.pb.segments
        delegate: T.Button {
            id: seg
            readonly property bool on: root.pb.running && root.pb.second >= modelData.start && root.pb.second < modelData.end
            width: ListView.view.width
            height: 44
            onClicked: root.pb.seek(modelData.start)
            background: Rectangle { radius: Theme.radiusS; color: seg.on ? Theme.selected : seg.down ? Theme.hover : "transparent" }
            contentItem: Item {
                Text { x: 12; anchors.verticalCenter: parent.verticalCenter; text: line.clock(modelData.start).slice(0, 5) + " – " + (modelData.end >= 86400 ? "24:00" : line.clock(modelData.end).slice(0, 5)); color: seg.on ? Theme.primary : Theme.text; font.pixelSize: Theme.textL }
                Text { anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter } visible: seg.on; text: "正在播放"; color: Theme.primary; font.pixelSize: Theme.textM }
            }
        }
    }
}
