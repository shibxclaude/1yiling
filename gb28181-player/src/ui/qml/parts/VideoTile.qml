import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import GbPlayer 1.0
import "."

// 一个画面窗口：视频、状态文字和底部信息条
Rectangle {
    id: root
    property var tile
    property bool selected: false
    property bool selectable: true
    property bool showBar: true
    property bool overlayName: false ///< 手机上把名称叠在画面里
    property bool detailed: false
    property string emptyText: "空闲画面"
    signal picked()
    signal zoomed()
    signal closed()
    signal dropped(real channel)
    readonly property bool empty: !tile || tile.channelId === 0
    color: Theme.video
    radius: Theme.radiusS

    VideoItem {
        id: video
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: bar.visible ? bar.top : parent.bottom; margins: root.selectable ? 2 : 0 }
        anchors.bottomMargin: 0
        tile: root.tile
        fill: app.settings.fill
        visible: !root.empty && root.tile.playing
    }
    MouseArea {
        anchors.fill: video
        enabled: root.selectable
        onClicked: root.picked()
        onDoubleClicked: if (!root.empty) root.zoomed()
    }
    Column {
        anchors.centerIn: video
        width: video.width - 16
        spacing: 2
        visible: root.empty || !root.tile.playing
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
            text: root.empty ? root.emptyText : root.tile.message
            color: root.empty || root.tile.busy ? Theme.textMuted : Theme.warning
            font.pixelSize: root.width < 260 ? Theme.textS : Theme.textM
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            visible: text !== "" && root.height > 110
            text: root.empty ? "" : root.tile.hint
            color: Theme.textMuted
            font.pixelSize: Theme.textS
        }
        GButton {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !root.empty && root.tile.canRetry && root.height > 150
            implicitHeight: 30
            text: "立即重试"
            onClicked: root.tile.retry()
        }
    }
    DropArea {
        id: drop
        anchors.fill: parent
        keys: ["channel"]
        onDropped: root.dropped(drag.source.channelId)
    }
    Rectangle {
        id: bar
        visible: root.showBar && !root.empty
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: root.selectable ? 2 : 0 }
        height: root.height < 160 ? 24 : 30
        color: Theme.surface
        Text {
            id: title
            anchors { left: parent.left; leftMargin: 8; verticalCenter: parent.verticalCenter }
            width: Math.min(implicitWidth, parent.width * 0.55)
            elide: Text.ElideRight
            text: root.empty ? "" : root.tile.name
            color: Theme.text
            font { pixelSize: Theme.textS; weight: Font.DemiBold }
        }
        Text {
            anchors { left: title.right; leftMargin: 8; right: close.visible ? close.left : parent.right; verticalCenter: parent.verticalCenter }
            elide: Text.ElideRight
            visible: app.settings.showStats
            text: root.empty ? "" : root.detailed ? root.tile.detail : root.tile.brief
            color: Theme.textMuted
            font.pixelSize: Theme.textS
        }
        T.Button {
            id: close
            visible: root.selectable
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            width: parent.height
            height: parent.height
            hoverEnabled: true
            Accessible.name: "停止播放"
            onClicked: root.closed()
            background: Rectangle { color: close.hovered || close.visualFocus ? Theme.hover : "transparent" }
            contentItem: Item { Icon { anchors.centerIn: parent; name: "close"; size: 18; color: Theme.textMuted } }
        }
    }
    Rectangle {
        visible: root.overlayName && !root.empty
        x: 4
        y: parent.height - height - 4
        width: Math.min(over.implicitWidth + 12, parent.width - 8)
        height: 20
        radius: Theme.radiusS
        color: Theme.video
        Text { id: over; anchors { fill: parent; leftMargin: 6; rightMargin: 6 } elide: Text.ElideRight; verticalAlignment: Text.AlignVCenter; text: root.empty ? "" : root.tile.name; color: Theme.text; font.pixelSize: Theme.textS }
    }
    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusS
        color: "transparent"
        visible: root.selected || drop.containsDrag
        border.width: 2
        border.color: Theme.primary
    }
}
