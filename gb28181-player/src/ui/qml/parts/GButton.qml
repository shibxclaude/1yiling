import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "."

T.Button {
    id: root
    property bool primary: false
    property color textColor: primary ? Theme.primaryInk : Theme.text
    implicitHeight: 36
    implicitWidth: Math.ceil(label.implicitWidth) + 24
    font.pixelSize: Theme.textM
    font.weight: primary ? Font.DemiBold : Font.Normal
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    Keys.onReturnPressed: clicked()
    contentItem: Text {
        id: label
        text: root.text
        font: root.font
        color: root.enabled ? root.textColor : Theme.disabled
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: Theme.radiusS
        color: root.primary ? (root.enabled ? (root.down ? "#3aa9b9" : root.hovered ? "#79d5e2" : Theme.primary) : Theme.raised)
                            : root.down ? Theme.selected : root.hovered && root.enabled ? Theme.hover : "transparent"
        border.width: root.primary || root.flat ? 0 : 1
        border.color: root.enabled ? Theme.borderStrong : Theme.border
        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            visible: root.visualFocus
            color: "transparent"
            radius: Theme.radiusS + 3
            border.width: 2
            border.color: Theme.primary
        }
    }
}
