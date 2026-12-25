import QtQuick 2.12
import "."

// 统一线宽的线条图标，24×24 坐标
Canvas {
    id: root
    property string name
    property color color: Theme.text
    property real size: 24
    readonly property var shapes: ({
        arrow: [[12, 19, 12, 5], [6, 11, 12, 5, 18, 11]],
        stop: [[7, 7, 17, 7, 17, 17, 7, 17, 7, 7]],
        close: [[7, 7, 17, 17], [17, 7, 7, 17]],
        back: [[15, 5, 8, 12, 15, 19]],
        next: [[9, 6, 15, 12, 9, 18]]
    })
    width: size
    height: size
    onColorChanged: requestPaint()
    onNameChanged: requestPaint()
    onPaint: {
        var c = getContext("2d")
        c.reset()
        c.scale(size / 24, size / 24)
        c.strokeStyle = color
        c.lineWidth = 2
        c.lineCap = "round"
        c.lineJoin = "round"
        var lines = shapes[name] || []
        for (var i = 0; i < lines.length; ++i) {
            c.beginPath()
            c.moveTo(lines[i][0], lines[i][1])
            for (var k = 2; k < lines[i].length; k += 2)
                c.lineTo(lines[i][k], lines[i][k + 1])
            c.stroke()
        }
    }
}
