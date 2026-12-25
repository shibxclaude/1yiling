import QtQuick 2.12
import QtQuick.Templates 2.12 as T
import QtQuick.Window 2.12
import "../parts"

Window {
    id: window
    property bool full: false
    property bool choosing: false ///< 正在为回放选择通道
    visible: true
    width: 390
    height: 844
    title: "视频播放器"
    color: Theme.bg
    Component.onCompleted: if (app.live.size > 4) app.live.size = 4
    function setFull(on) {
        full = on
        app.setLandscape(on)
    }
    function watch(channel) {
        var wall = app.live
        if (wall.size === 1) {
            wall.assign(wall.selected, channel)
            return
        }
        // 有空窗口就先用空窗口，不顶掉正在看的
        for (var i = 0; wall.current.channelId && i < wall.size; ++i)
            if (!wall.tiles[i].channelId)
                wall.select(i)
        wall.place(channel)
    }
    onClosing: { // 手机的返回键
        if (full || choosing || app.page === "live" || app.page === "playback") {
            close.accepted = false
            if (full) setFull(false)
            else if (choosing) choosing = false
            else app.page = "devices"
        }
    }
    Connections {
        target: app
        onNotice: toast.show(text) // Qt 5.12 不支持 function onX() 写法
        onPageChanged: { if (window.full) window.setFull(false); window.choosing = false }
    }
    Item {
        anchors { fill: parent; bottomMargin: nav.visible ? nav.height : 0 }
        LoginPage { anchors.fill: parent; visible: app.page === "login"; fieldHeight: 48 }
        DevicesPage { anchors.fill: parent; visible: app.page === "devices"; onChosen: { window.watch(channel); app.page = "live" } }
        LivePage { anchors.fill: parent; visible: app.page === "live" && !window.full; onFull: window.setFull(true) }
        PlaybackPage { anchors.fill: parent; visible: app.page === "playback" && !window.choosing && !window.full; onChoose: window.choosing = true; onFull: window.setFull(true) }
        DevicesPage { anchors.fill: parent; visible: window.choosing; forPlayback: true; onChosen: { window.choosing = false; if (channel) app.playback.open(channel) } }
    }
    FullView { anchors.fill: parent; visible: window.full; tile: app.page === "playback" ? app.playback.tile : app.live.current; onLeave: window.setFull(false) }
    Rectangle {
        id: nav
        visible: app.page !== "login" && !window.full
        anchors.bottom: parent.bottom
        width: parent.width
        height: 56
        color: Theme.surface
        Rectangle { width: parent.width; height: 1; color: Theme.border }
        Row {
            Repeater {
                model: [["devices", "设备"], ["live", "播放"], ["playback", "回放"]]
                T.Button {
                    id: tab
                    readonly property bool on: app.page === modelData[0]
                    width: window.width / 3
                    height: nav.height
                    onClicked: app.page = modelData[0]
                    contentItem: Text { text: modelData[1]; color: tab.on ? Theme.primary : Theme.textMuted; font { pixelSize: Theme.textL; weight: tab.on ? Font.DemiBold : Font.Normal } horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: tab.down ? Theme.hover : "transparent" }
                }
            }
        }
    }
    Toast { id: toast; anchors.bottom: parent.bottom; anchors.bottomMargin: 80 }
}
