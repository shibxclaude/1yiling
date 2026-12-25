import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "../parts"

Rectangle {
    id: root
    property int index: -1
    property var ids: []
    property bool confirming: false
    color: Theme.bg
    function open(i) {
        index = i
        confirming = false
        var g = i >= 0 ? app.cruise.groups[i] : { name: "", channels: [] }
        name.text = g.name
        name.error = ""
        ids = g.channels.slice()
    }
    readonly property var names: {
        var m = {}
        app.devices.forEach(function(d) { d.channels.forEach(function(c) { m[c.id] = c.name + "（" + d.name + "）" }) })
        return m
    }
    function flip(id) { ids = ids.indexOf(id) >= 0 ? ids.filter(function(x) { return x !== id }) : ids.concat([id]) }
    Item {
        anchors { top: parent.top; bottom: parent.bottom; topMargin: 24; bottomMargin: 24; horizontalCenter: parent.horizontalCenter }
        width: Math.min(parent.width - 32, 1080)
        GField { id: name; width: 360; label: "轮巡组名称"; input.maximumLength: 30 }
        Row {
            anchors.right: parent.right
            y: 24
            spacing: 8
            GButton { visible: root.index >= 0; height: 40; text: root.confirming ? "确认删除“" + name.text + "”" : "删除轮巡组"; textColor: Theme.danger; onClicked: { if (!root.confirming) { root.confirming = true; return } app.cruise.remove(root.index); app.page = "cruise" } }
            GButton { height: 40; text: "取消"; onClicked: app.page = "cruise" }
            GButton { height: 40; primary: true; text: "保存轮巡组"; onClicked: { name.error = app.cruise.save(root.index, name.text, root.ids); if (!name.error) app.page = "cruise" } }
        }
        Item {
            id: left
            anchors { top: parent.top; topMargin: 104; bottom: parent.bottom; left: parent.left }
            width: parent.width / 2 - 12
            Text { id: h1; text: "全部通道"; color: Theme.text; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
            ListView {
                anchors { top: h1.bottom; topMargin: 8; left: parent.left; right: parent.right; bottom: parent.bottom }
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: app.devices
                delegate: Column {
                    width: ListView.view.width
                    readonly property var device: modelData
                    Item {
                        width: parent.width
                        height: 40
                        Text { anchors.verticalCenter: parent.verticalCenter; width: parent.width - 140; elide: Text.ElideRight; text: device.name; color: Theme.text; font { pixelSize: Theme.textM; weight: Font.DemiBold } }
                        GButton { anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter } flat: true; textColor: Theme.primary; text: "加入整台设备"; onClicked: root.ids = root.ids.concat(device.channels.map(function(c) { return c.id }).filter(function(x) { return root.ids.indexOf(x) < 0 })) }
                    }
                    Repeater {
                        model: device.channels
                        GCheck { x: 12; width: parent.width - 20; text: modelData.name; checked: root.ids.indexOf(modelData.id) >= 0; onClicked: { root.flip(modelData.id); checked = Qt.binding(function() { return root.ids.indexOf(modelData.id) >= 0 }) } }
                    }
                }
            }
        }
        Item {
            anchors { top: left.top; bottom: parent.bottom; right: parent.right }
            width: left.width
            Text { id: h2; text: "播放顺序"; color: Theme.text; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
            Text { id: count; anchors.top: h2.bottom; text: root.ids.length ? "共 " + root.ids.length + " 个通道，" + app.cruise.size + " 分屏时分 " + Math.ceil(root.ids.length / app.cruise.size) + " 批" : "还没有通道，从左侧勾选后会显示在这里。"; color: Theme.textMuted; font.pixelSize: Theme.textM }
            ListView {
                id: order
                anchors { top: count.bottom; topMargin: 8; left: parent.left; right: parent.right; bottom: parent.bottom }
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: root.ids.length
                delegate: Item {
                    readonly property real channel: root.ids[index] || 0
                    width: ListView.view.width
                    height: 44
                    Rectangle { width: parent.width; height: 1; color: Theme.border }
                    Text { id: no; width: 28; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignRight; text: index + 1; color: Theme.textMuted; font.pixelSize: Theme.textM }
                    Text { anchors { left: no.right; leftMargin: 12; right: acts.left; rightMargin: 8; verticalCenter: parent.verticalCenter } elide: Text.ElideRight; text: root.names[channel] || "已从平台删除的通道"; color: root.names[channel] ? Theme.text : Theme.warning; font.pixelSize: Theme.textM }
                    Row {
                        id: acts
                        anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
                        spacing: 8
                        GButton { height: 32; text: "上移"; enabled: index > 0; onClicked: { var v = root.ids.slice(), y = order.contentY; v.splice(index - 1, 0, v.splice(index, 1)[0]); root.ids = v; order.contentY = y } }
                        GButton { height: 32; text: "移出"; onClicked: root.flip(channel) }
                    }
                }
            }
        }
    }
}
