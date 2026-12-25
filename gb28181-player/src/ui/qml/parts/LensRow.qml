import QtQuick 2.12
import "."

// 变倍、聚焦、光圈中的一行
Row {
    id: root
    property real channel: 0
    property string label
    property var less: ["", ""] ///< [文字, 指令]
    property var more: ["", ""]
    property int buttonWidth: 64
    property int buttonHeight: 40
    spacing: 4
    GButton { width: root.buttonWidth; height: root.buttonHeight; text: root.less[0]; Accessible.name: root.label + root.less[0]; onPressed: app.ptz.press(root.channel, root.less[1]); onReleased: app.ptz.release(); onCanceled: app.ptz.release() }
    Text { width: root.width - root.buttonWidth * 2 - 8; height: root.buttonHeight; visible: root.label !== ""; text: root.label; color: Theme.text; font.pixelSize: Theme.textM; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
    GButton { width: root.buttonWidth; height: root.buttonHeight; text: root.more[0]; Accessible.name: root.label + root.more[0]; onPressed: app.ptz.press(root.channel, root.more[1]); onReleased: app.ptz.release(); onCanceled: app.ptz.release() }
}
