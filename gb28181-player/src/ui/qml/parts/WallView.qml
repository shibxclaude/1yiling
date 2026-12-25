import QtQuick 2.12
import "."

// 按 1、4、9、16 分屏排列窗口。16 个窗口始终存在，切换布局时不重建。
Item {
    id: root
    property var wall
    property bool selectable: false
    property int gap: 4
    property bool overlayName: false
    property string emptyText
    readonly property int n: Math.round(Math.sqrt(wall.size))
    Repeater {
        model: root.wall.tiles
        VideoTile {
            readonly property bool single: root.wall.size === 1
            readonly property int slot: single ? 0 : index
            visible: single ? index === root.wall.selected : index < root.wall.size
            width: (root.width - root.gap * (root.n - 1)) / root.n
            height: (root.height - root.gap * (root.n - 1)) / root.n
            x: slot % root.n * (width + root.gap)
            y: Math.floor(slot / root.n) * (height + root.gap)
            tile: modelData
            selectable: root.selectable
            showBar: !root.overlayName
            overlayName: root.overlayName
            selected: root.selectable && !single && index === root.wall.selected
            detailed: single
            emptyText: root.emptyText ? root.emptyText : root.selectable && index === root.wall.selected ? "从左侧选择通道" : root.selectable ? "空闲画面" : ""
            onPicked: root.wall.select(index)
            onZoomed: root.wall.toggleZoom(index)
            onClosed: root.wall.assign(index, 0)
            onDropped: { root.wall.select(index); root.wall.assign(index, channel) }
        }
    }
}
