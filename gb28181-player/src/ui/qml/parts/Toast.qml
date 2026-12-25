import QtQuick 2.12
import "."

// 短暂提示，几秒后消失
Rectangle {
    id: root
    function show(text) {
        label.text = text
        opacity = 1
        timer.restart()
    }
    anchors.horizontalCenter: parent.horizontalCenter
    width: Math.min(label.implicitWidth + 32, parent.width - 32)
    height: label.height + 20
    radius: Theme.radiusM
    color: Theme.raised
    border.width: 1
    border.color: Theme.borderStrong
    opacity: 0
    visible: opacity > 0
    z: 100
    Behavior on opacity { NumberAnimation { duration: 160; easing.type: Easing.OutQuad } }
    Timer { id: timer; interval: 4000; onTriggered: root.opacity = 0 }
    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.parent.width - 64)
        wrapMode: Text.Wrap
        font.pixelSize: Theme.textM
        color: Theme.text
    }
}
