import QtQuick 2.12
import "."

Rectangle {
    id: root
    property int fieldHeight: 44
    color: Theme.bg
    function focusFirst() { if (visible) (!server.text ? server : !user.text ? user : password).input.forceActiveFocus() }
    onVisibleChanged: focusFirst()
    Component.onCompleted: focusFirst()
    Column {
        anchors.centerIn: parent
        width: Math.min(400, root.width - 48)
        spacing: 20
        visible: !app.fingerprint
        Column {
            width: parent.width
            spacing: 4
            Text { text: "视频播放器"; color: Theme.text; font { pixelSize: 28; weight: Font.DemiBold } }
            Text { text: "登录后查看实时视频和录像"; color: Theme.textMuted; font.pixelSize: Theme.textM }
        }
        GField { id: server; width: parent.width; fieldHeight: root.fieldHeight; label: "服务器地址"; text: app.server; input.placeholderText: "例如 192.168.1.10"; input.inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoPredictiveText; onAccepted: user.input.forceActiveFocus() }
        GField { id: user; width: parent.width; fieldHeight: root.fieldHeight; label: "用户名"; text: app.user; input.inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText; onAccepted: password.input.forceActiveFocus() }
        GField { id: password; width: parent.width; fieldHeight: root.fieldHeight; label: "密码"; input.echoMode: TextInput.Password; error: app.loginError; onAccepted: submit.clicked() }
        GCheck { id: keep; text: "保持登录"; checked: true }
        GButton {
            id: submit
            width: parent.width
            height: 48
            primary: true
            font.pixelSize: Theme.textL
            enabled: !app.loggingIn
            text: app.loggingIn ? "正在登录" : "登录"
            onClicked: { app.login(server.text, user.text, password.text, keep.checked); password.text = "" }
        }
    }
    Column {
        anchors.centerIn: parent
        width: Math.min(440, root.width - 48)
        spacing: 20
        visible: !!app.fingerprint
        Column {
            width: parent.width
            spacing: 8
            Text { width: parent.width; wrapMode: Text.Wrap; text: app.certificateChanged ? "服务器的证书变了" : "第一次连接这台服务器"; color: app.certificateChanged ? Theme.warning : Theme.text; font { pixelSize: 24; weight: Font.DemiBold } }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                color: Theme.textMuted
                font.pixelSize: Theme.textM
                text: app.certificateChanged ? "如果管理员没有更换过证书，可能有人在冒充服务器，请不要继续。" : "请向管理员核对下面的证书指纹。一致就可以信任，以后不再询问。"
            }
        }
        Rectangle {
            width: parent.width
            height: finger.height + 32
            radius: Theme.radiusM
            color: Theme.surface
            border.width: 1
            border.color: Theme.borderStrong
            Column {
                id: finger
                x: 16
                y: 16
                width: parent.width - 32
                spacing: 4
                Text { text: app.server + " 的证书指纹"; color: Theme.textMuted; font.pixelSize: Theme.textM }
                TextEdit { width: parent.width; readOnly: true; selectByMouse: true; wrapMode: TextEdit.WrapAnywhere; text: app.fingerprint; color: Theme.text; selectionColor: Theme.primary; font { pixelSize: Theme.textM; family: "monospace" } }
            }
        }
        Row {
            width: parent.width
            spacing: 12
            GButton { width: (parent.width - 12) / 2; height: 48; text: "返回"; onClicked: app.answerCertificate(false) }
            GButton { width: (parent.width - 12) / 2; height: 48; primary: true; text: "信任并登录"; onClicked: app.answerCertificate(true) }
        }
    }
}
