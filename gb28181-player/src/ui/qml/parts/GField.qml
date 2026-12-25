import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import "."

Column {
    id: root
    property alias label: caption.text
    property alias text: field.text
    property alias input: field
    property string hint: ""
    property string error
    property int fieldHeight: 40
    signal accepted()
    spacing: 4
    Text {
        id: caption
        visible: text !== ""
        font.pixelSize: Theme.textM
        color: Theme.text
    }
    T.TextField {
        id: field
        width: root.width
        height: root.fieldHeight
        leftPadding: 12
        rightPadding: 12
        verticalAlignment: TextInput.AlignVCenter
        font.pixelSize: root.fieldHeight > 40 ? Theme.textL : Theme.textM
        color: Theme.text
        selectionColor: Theme.primary
        selectedTextColor: Theme.primaryInk
        placeholderTextColor: "#93a6ad"
        selectByMouse: true
        Accessible.name: root.label || root.hint || placeholderText
        onAccepted: root.accepted()
        Text {
            anchors.fill: parent
            anchors.leftMargin: 12
            verticalAlignment: Text.AlignVCenter
            visible: !field.text && !field.preeditText
            text: field.placeholderText
            font: field.font
            color: field.placeholderTextColor
        }
        background: Rectangle {
            radius: Theme.radiusS
            color: Theme.bg
            border.width: field.activeFocus ? 2 : 1
            border.color: root.error ? Theme.danger : field.activeFocus ? Theme.primary : Theme.borderStrong
        }
    }
    Text {
        visible: root.error !== ""
        width: root.width
        wrapMode: Text.Wrap
        text: root.error
        font.pixelSize: Theme.textM
        color: Theme.danger
    }
}
