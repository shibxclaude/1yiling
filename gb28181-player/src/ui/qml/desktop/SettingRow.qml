import QtQuick 2.12
import "../parts"

Item {
    id: root
    property string label
    property string help
    default property alias control: holder.data
    height: 64
    Rectangle { width: parent.width; height: 1; color: Theme.border }
    Column {
        anchors { left: parent.left; right: holder.left; rightMargin: 24; verticalCenter: parent.verticalCenter }
        Text { width: parent.width; elide: Text.ElideRight; text: root.label; color: Theme.text; font.pixelSize: Theme.textM }
        Text { width: parent.width; elide: Text.ElideMiddle; text: root.help; color: Theme.textMuted; font.pixelSize: Theme.textS }
    }
    Item { id: holder; anchors { right: parent.right; verticalCenter: parent.verticalCenter } width: childrenRect.width; height: childrenRect.height }
}
