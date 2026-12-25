import QtQuick 2.12
import QtQuick.Window 2.12
import "../parts"

Window {
    id: window
    property bool wide: false
    visible: true
    width: 1440
    height: 900
    minimumWidth: 1024
    minimumHeight: 700
    title: "视频播放器"
    color: Theme.bg
    function setWide(on) {
        wide = on
        on ? showFullScreen() : showNormal()
    }
    onClosing: {
        if (hasTray && app.settings.closeToTray && app.loggedIn) {
            close.accepted = false
            hide()
        } else {
            Qt.quit()
        }
    }
    Shortcut { sequence: "Esc"; enabled: window.wide; onActivated: window.setWide(false) }
    Shortcut { sequence: "F11"; enabled: ["live", "cruise", "playback"].indexOf(app.page) >= 0; onActivated: window.setWide(!window.wide) }
    Connections {
        target: app
        onNotice: toast.show(text) // Qt 5.12 不支持 function onX() 写法
        onPageChanged: if (window.wide) window.setWide(false)
    }
    TopBar { id: bar; width: parent.width; visible: app.page !== "login" && !window.wide }
    Item {
        anchors { fill: parent; topMargin: bar.visible ? bar.height : 0 }
        LoginPage { anchors.fill: parent; visible: app.page === "login" }
        LivePage { anchors.fill: parent; visible: app.page === "live"; wide: window.wide; onToggleWide: window.setWide(!window.wide) }
        PlaybackPage { anchors.fill: parent; visible: app.page === "playback"; wide: window.wide; onToggleWide: window.setWide(!window.wide) }
        CruisePage { anchors.fill: parent; visible: app.page === "cruise"; wide: window.wide; onToggleWide: window.setWide(!window.wide); onEdit: { editor.open(index); app.page = "cruiseEdit" } }
        CruiseEditPage { id: editor; anchors.fill: parent; visible: app.page === "cruiseEdit" }
        SettingsPage { anchors.fill: parent; visible: app.page === "settings" }
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        visible: window.wide
        acceptedButtons: Qt.NoButton
        hoverEnabled: true
        cursorShape: leave.opacity > 0 ? Qt.ArrowCursor : Qt.BlankCursor
        onPositionChanged: { leave.opacity = 1; hide.restart() }
        onVisibleChanged: if (visible) { leave.opacity = 1; hide.restart() }
        Timer { id: hide; interval: 3000; onTriggered: leave.opacity = 0 }
    }
    GButton { id: leave; anchors { right: parent.right; top: parent.top; margins: 16 } visible: window.wide && opacity > 0; primary: true; text: "退出全屏"; onClicked: window.setWide(false) }
    Toast { id: toast; anchors.bottom: parent.bottom; anchors.bottomMargin: 32 }
}
