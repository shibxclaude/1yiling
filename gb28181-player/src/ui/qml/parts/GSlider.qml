import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "."

T.Slider {
    id: root
    implicitHeight: 24
    implicitWidth: 200
    focusPolicy: Qt.StrongFocus
    background: Rectangle {
        x: 0
        y: (root.height - height) / 2
        width: root.width
        height: 6
        radius: 3
        color: Theme.border
        Rectangle {
            width: root.visualPosition * (parent.width - 16) + 8
            height: parent.height
            radius: 3
            color: Theme.primary
        }
    }
    handle: Rectangle {
        x: root.visualPosition * (root.width - width)
        y: (root.height - height) / 2
        width: 16
        height: 16
        radius: 8
        color: Theme.primary
        border.width: root.visualFocus ? 2 : 0
        border.color: Theme.text
    }
}
