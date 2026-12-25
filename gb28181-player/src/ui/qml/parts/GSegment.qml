import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "."

// 一组互斥选项。options: [{text, value}]
Rectangle {
    id: root
    property var options: []
    property var value
    property int itemHeight: 34
    property bool stretch: false
    signal picked(var value)
    implicitWidth: row.implicitWidth + 2
    implicitHeight: itemHeight + 2
    radius: Theme.radiusS
    color: "transparent"
    border.width: 1
    border.color: Theme.borderStrong
    Row {
        id: row
        anchors.centerIn: parent
        Repeater {
            model: root.options
            T.Button {
                id: b
                readonly property bool on: root.value === modelData.value
                height: root.itemHeight
                width: root.stretch ? (root.width - 2) / root.options.length : Math.ceil(t.implicitWidth) + 28
                hoverEnabled: true
                focusPolicy: Qt.StrongFocus
                onClicked: if (!on) root.picked(modelData.value)
                contentItem: Text {
                    id: t
                    text: modelData.text
                    font.pixelSize: Theme.textM
                    color: b.on ? Theme.primaryInk : Theme.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: b.on ? Theme.primary : b.hovered ? Theme.hover : "transparent"
                    radius: Theme.radiusS - 1
                    border.width: b.visualFocus ? 2 : 0
                    border.color: b.on ? Theme.text : Theme.primary
                }
            }
        }
    }
}
