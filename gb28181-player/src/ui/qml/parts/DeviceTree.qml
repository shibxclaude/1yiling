import QtQuick 2.12
import QtQuick.Window 2.12
import QtQuick.Templates 2.12 as T
import "."

// 设备和通道列表。拍平成一个列表，通道很多时也只创建看得见的行。
ListView {
    id: root
    property string query
    property real currentId: 0
    property var playingIds: ({})
    property bool draggable: false
    property bool touch: false ///< 手机上行更高、字更大
    property var collapsed: ({})
    signal activated(real channel)

    readonly property var rows: {
        var out = [], list = app.devices, q = query.trim().toLowerCase()
        for (var i = 0; i < list.length; ++i) {
            var d = list[i], hit = !q || d.name.toLowerCase().indexOf(q) >= 0
            var items = d.channels.filter(function(c) { return hit || c.name.toLowerCase().indexOf(q) >= 0 })
            if (!hit && !items.length)
                continue
            var folded = !q && collapsed[d.id] === true
            out.push({ head: true, id: d.id, name: d.name, online: d.online, folded: folded, count: d.channels.length })
            if (!folded)
                items.forEach(function(c) { out.push({ head: false, id: c.id, name: c.name, online: c.online }) })
        }
        return out
    }
    clip: true
    model: rows.length
    boundsBehavior: Flickable.StopAtBounds
    T.ScrollBar.vertical: T.ScrollBar {
        id: bar
        width: 8
        visible: size < 1
        contentItem: Rectangle { implicitWidth: 8; radius: 4; color: bar.pressed ? Theme.textMuted : Theme.borderStrong }
    }
    delegate: T.ItemDelegate {
        id: item
        readonly property var row: root.rows[index] || ({ head: true, name: "", id: 0 })
        readonly property bool current: !row.head && row.id === root.currentId
        width: ListView.view.width - 10
        height: row.head ? (root.touch ? 44 : 36) : (root.touch ? 56 : 32)
        hoverEnabled: true
        focusPolicy: Qt.StrongFocus
        onClicked: {
            if (row.head) {
                var c = Object.assign({}, root.collapsed)
                c[row.id] = !row.folded
                root.collapsed = c
            } else {
                root.activated(row.id)
            }
        }
        background: Rectangle {
            radius: Theme.radiusS
            color: item.current ? Theme.selected : item.hovered ? Theme.hover : "transparent"
            border.width: item.visualFocus ? 2 : 0
            border.color: Theme.primary
        }
        contentItem: Item {
            Icon { id: fold; visible: item.row.head; x: 0; anchors.verticalCenter: parent.verticalCenter; size: 16; name: "next"; color: Theme.textMuted; rotation: item.row.folded ? 0 : 90 }
            Text {
                anchors { left: parent.left; leftMargin: 20; right: note.left; rightMargin: 8; verticalCenter: parent.verticalCenter }
                elide: Text.ElideRight
                text: item.row.name
                font { pixelSize: root.touch && !item.row.head ? Theme.textL : Theme.textM; weight: item.row.head ? Font.DemiBold : Font.Normal }
                color: item.current ? Theme.primary : item.row.head || item.row.online ? Theme.text : Theme.textMuted
            }
            Icon { visible: root.touch && !item.row.head; anchors { right: parent.right; verticalCenter: parent.verticalCenter } size: 20; name: "next"; color: Theme.textMuted }
            Text {
                id: note
                anchors { right: parent.right; rightMargin: root.touch && !item.row.head ? 28 : 8; verticalCenter: parent.verticalCenter }
                text: item.row.head ? (item.row.online ? "在线" : "离线") : root.playingIds[item.row.id] ? "播放中" : ""
                color: item.row.head && item.row.online ? Theme.success : item.current ? Theme.primary : Theme.textMuted
                font.pixelSize: root.touch ? Theme.textM : Theme.textS
            }
        }
        DragHandler {
            id: drag
            target: null
            enabled: root.draggable && !item.row.head
            acceptedDevices: PointerDevice.Mouse
            grabPermissions: PointerHandler.CanTakeOverFromAnything
            onActiveChanged: {
                root.interactive = !active // 拖动通道时列表不跟着滚
                if (!active)
                    ghost.Drag.drop()
            }
        }
        Rectangle {
            id: ghost
            readonly property real channelId: item.row.id
            parent: root.Window.window ? root.Window.window.contentItem : root
            x: drag.centroid.scenePosition.x + 8
            y: drag.centroid.scenePosition.y + 8
            visible: Drag.active
            z: 200
            width: ghostName.implicitWidth + 24
            height: 32
            radius: Theme.radiusS
            color: Theme.primary
            Drag.active: drag.active
            Drag.hotSpot: Qt.point(-8, -8)
            Drag.keys: ["channel"]
            Text { id: ghostName; anchors.centerIn: parent; text: item.row.name; color: Theme.primaryInk; font.pixelSize: Theme.textM }
        }
    }
    Text {
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8 }
        wrapMode: Text.Wrap
        visible: root.count === 0
        color: app.devicesError ? Theme.warning : Theme.textMuted
        font.pixelSize: Theme.textM
        text: app.devicesError ? app.devicesError : !app.devicesLoaded ? "正在获取设备列表" : root.query ? "没有找到，换个名称试试" : "平台上还没有设备，请先在网页端添加"
    }
}
