import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "."

T.CheckBox {
    id: root
    implicitHeight: 36
    implicitWidth: label.implicitWidth + 30
    focusPolicy: Qt.StrongFocus
    indicator: Rectangle {
        y: (root.height - height) / 2
        width: 18
        height: 18
        radius: 3
        color: root.checked ? Theme.primary : Theme.bg
        border.width: root.visualFocus ? 2 : 1
        border.color: root.visualFocus ? Theme.text : root.checked ? Theme.primary : Theme.borderStrong
        Canvas {
            anchors.fill: parent
            visible: root.checked
            onPaint: {
                var c = getContext("2d")
                c.strokeStyle = Theme.primaryInk
                c.lineWidth = 2
                c.moveTo(4, 9)
                c.lineTo(8, 13)
                c.lineTo(14, 5)
                c.stroke()
            }
        }
    }
    contentItem: Text {
        id: label
        leftPadding: 30
        text: root.text
        font.pixelSize: Theme.textM
        color: Theme.text
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
