import QtQuick 2.12
import QtQuick.Layouts 1.12
import QtQuick.Templates 2.12 as T
import "../parts"

Rectangle {
    id: root
    property bool wide: false
    signal toggleWide()
    signal edit(int index)
    readonly property var c: app.cruise
    color: Theme.bg
    RowLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            visible: !root.wide
            Layout.preferredWidth: 296
            Layout.fillHeight: true
            color: Theme.surface
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.border }
            Column {
                x: 16
                y: 16
                width: parent.width - 32
                spacing: 24
                Column {
                    width: parent.width
                    spacing: 8
                    Text { text: "轮巡组"; color: Theme.text; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
                    ListView {
                        width: parent.width
                        height: Math.min(contentHeight, 200)
                        clip: true
                        spacing: 4
                        model: root.c.groups
                        delegate: T.Button {
                            id: g
                            readonly property bool on: index === root.c.group
                            width: ListView.view.width
                            height: 40
                            hoverEnabled: true
                            onClicked: root.c.group = index
                            background: Rectangle { radius: Theme.radiusS; color: g.on ? Theme.selected : g.hovered ? Theme.hover : "transparent"; border.width: g.visualFocus ? 2 : 0; border.color: Theme.primary }
                            contentItem: Item {
                                Text { anchors { left: parent.left; leftMargin: 12; right: num.left; rightMargin: 8; verticalCenter: parent.verticalCenter } elide: Text.ElideRight; text: modelData.name; color: g.on ? Theme.primary : Theme.text; font.pixelSize: Theme.textM }
                                Text { id: num; anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter } text: modelData.channels.length + " 个通道"; color: g.on ? Theme.primary : Theme.textMuted; font.pixelSize: Theme.textS }
                            }
                        }
                    }
                    Row {
                        width: parent.width
                        spacing: 8
                        GButton { width: (parent.width - 8) / 2; text: "新建轮巡组"; onClicked: root.edit(-1) }
                        GButton { width: (parent.width - 8) / 2; text: "编辑通道"; enabled: root.c.groups.length > 0; onClicked: root.edit(root.c.group) }
                    }
                }
                Column {
                    width: parent.width
                    spacing: 16
                    Text { text: "播放方式"; color: Theme.text; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
                    Column {
                        width: parent.width
                        spacing: 4
                        Text { text: "分屏"; color: Theme.textMuted; font.pixelSize: Theme.textM }
                        GSegment { width: parent.width; stretch: true; options: [{ text: "4 分屏", value: 4 }, { text: "9 分屏", value: 9 }, { text: "16 分屏", value: 16 }]; value: root.c.size; onPicked: root.c.size = value }
                    }
                    Column {
                        width: parent.width
                        spacing: 4
                        Text { text: "切换"; color: Theme.textMuted; font.pixelSize: Theme.textM }
                        GSegment { width: parent.width; stretch: true; options: [{ text: "整批切换", value: 0 }, { text: "逐窗切换", value: 1 }]; value: root.c.mode; onPicked: root.c.mode = value }
                    }
                    Column {
                        width: parent.width
                        spacing: 4
                        Item {
                            width: parent.width
                            height: 20
                            Text { text: "每批停留"; color: Theme.textMuted; font.pixelSize: Theme.textM }
                            Text { anchors.right: parent.right; text: root.c.stay + " 秒"; color: Theme.text; font.pixelSize: Theme.textM }
                        }
                        GSlider { width: parent.width; from: 10; to: 600; stepSize: 10; snapMode: GSlider.SnapAlways; value: root.c.stay; onMoved: root.c.stay = value; Accessible.name: "每批停留秒数" }
                        Item {
                            width: parent.width
                            height: 16
                            Text { text: "10 秒"; color: Theme.textMuted; font.pixelSize: Theme.textS }
                            Text { anchors.right: parent.right; text: "10 分钟"; color: Theme.textMuted; font.pixelSize: Theme.textS }
                        }
                    }
                }
            }
            Column {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 16 }
                spacing: 8
                GButton { width: parent.width; height: 44; primary: true; enabled: root.c.batches > 0; text: root.c.running ? "暂停轮巡" : "开始轮巡"; onClicked: root.c.toggle() }
                GButton { width: parent.width; height: 40; text: "大屏显示"; onClicked: root.toggleWide() }
            }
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
                Layout.preferredHeight: 44
                spacing: 16
                Text { text: root.c.groups.length ? root.c.groups[root.c.group].name : "轮巡"; color: Theme.text; elide: Text.ElideRight; Layout.maximumWidth: 240; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
                Text { visible: root.c.batches > 0; text: "第 " + root.c.batch + " 批，共 " + root.c.batches + " 批"; color: Theme.textMuted; font.pixelSize: Theme.textM }
                Item { Layout.fillWidth: true }
                Text { visible: root.c.batches > 0; text: !root.c.running ? "已暂停" : root.c.batches < 2 ? "一屏已全部显示" : root.c.left + " 秒后切换"; color: root.c.running ? Theme.text : Theme.warning; font.pixelSize: Theme.textM }
                GButton { text: "上一批"; enabled: root.c.batches > 1; onClicked: root.c.step(-1) }
                GButton { text: "下一批"; enabled: root.c.batches > 1; onClicked: root.c.step(1) }
            }
            Rectangle {
                visible: !root.wide
                Layout.fillWidth: true
                height: 4
                radius: 2
                color: Theme.border
                Rectangle { width: root.c.batches > 1 ? parent.width * (1 - root.c.left / root.c.stay) : 0; height: 4; radius: 2; color: Theme.primary }
            }
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                WallView { anchors.fill: parent; wall: root.c.wall }
                Text { anchors.centerIn: parent; width: Math.min(parent.width - 48, 420); horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; visible: root.c.batches === 0; text: root.c.note; color: Theme.text; font.pixelSize: Theme.textL }
            }
            Text {
                visible: !root.wide && text !== ""
                Layout.fillWidth: true
                elide: Text.ElideRight
                color: Theme.textMuted
                font.pixelSize: Theme.textS
                text: root.c.batches === 0 ? "" : (root.c.note ? root.c.note + "  " : "") + (root.c.upcoming ? "下一批：" + root.c.upcoming : "")
            }
        }
    }
}
