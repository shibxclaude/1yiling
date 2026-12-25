import QtQuick 2.12
import QtQuick.Dialogs 1.2
import "../parts"

Rectangle {
    id: root
    readonly property var s: app.settings
    color: Theme.bg
    readonly property var groups: [
        { name: "播放", rows: [
            { key: "quality", label: "分屏时的画质", help: "流畅更省电脑性能，单画面始终用高清", options: [{ text: "流畅", value: 0 }, { text: "高清", value: 1 }] },
            { key: "showStats", label: "画面信息", help: "在画面下方显示分辨率、帧率和码率", options: [{ text: "显示", value: true }, { text: "隐藏", value: false }] },
            { key: "fill", label: "画面比例", help: "完整显示时可能有黑边，铺满时会裁掉边缘", options: [{ text: "完整显示", value: false }, { text: "铺满窗口", value: true }] }] },
        { name: "轮巡", rows: [
            { key: "stagger", label: "窗口切换间隔", help: "间隔越短，整批切换越快，对录像机的压力也越大", options: [{ text: "100 毫秒", value: 100 }, { text: "200 毫秒", value: 200 }, { text: "500 毫秒", value: 500 }] },
            { key: "autoCruise", label: "启动后自动轮巡", help: "登录后继续上次的轮巡组", options: [{ text: "关闭", value: false }, { text: "开启", value: true }] }] },
        { name: "程序", rows: [
            { key: "closeToTray", label: "关闭窗口时", help: hasTray ? "最小化后仍会继续播放和轮巡" : "这台电脑没有系统托盘，关闭窗口会直接退出", options: hasTray ? [{ text: "最小化到托盘", value: true }, { text: "退出程序", value: false }] : [{ text: "退出程序", value: true }] },
            { key: "verbose", label: "日志级别", help: "排查问题时再选详细", options: [{ text: "普通", value: false }, { text: "详细", value: true }] }] }]
    Flickable {
        anchors.fill: parent
        contentHeight: page.height + 80
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        Column {
            id: page
            anchors.horizontalCenter: parent.horizontalCenter
            y: 32
            width: Math.min(root.width - 32, 720)
            spacing: 32
            Text { text: "设置"; color: Theme.text; font { pixelSize: Theme.textXl; weight: Font.DemiBold } }
            Repeater {
                model: root.groups
                Column {
                    width: page.width
                    Text { text: modelData.name; color: Theme.text; bottomPadding: 8; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
                    Repeater {
                        model: modelData.rows
                        SettingRow {
                            width: page.width
                            label: modelData.label
                            help: modelData.help
                            GSegment { options: modelData.options; value: root.s[modelData.key]; onPicked: root.s[modelData.key] = value }
                        }
                    }
                }
            }
            Column {
                width: page.width
                Text { text: "服务器和文件"; color: Theme.text; bottomPadding: 8; font { pixelSize: Theme.textL; weight: Font.DemiBold } }
                SettingRow { width: page.width; label: app.server; help: "当前账号 " + app.user; GButton { text: "退出登录"; onClicked: app.logout() } }
                SettingRow { width: page.width; label: "抓图保存位置"; help: root.s.pictures; Row { spacing: 8; GButton { text: "打开"; onClicked: app.openFolder(root.s.pictures) } GButton { text: "更改位置"; onClicked: folder.open() } } }
                SettingRow { width: page.width; label: "运行日志"; help: "保留 14 天，不含密码"; GButton { text: "打开日志文件夹"; onClicked: app.openFolder(app.logDir()) } }
                Text { topPadding: 12; text: "版本 " + Qt.application.version; color: Theme.textMuted; font.pixelSize: Theme.textS }
            }
        }
    }
    FileDialog { id: folder; title: "选择抓图保存位置"; selectFolder: true; onAccepted: root.s.pictures = app.toLocal(folder.fileUrl) }
}
