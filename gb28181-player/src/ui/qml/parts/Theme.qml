pragma Singleton
import QtQuick 2.12

// 取自 1webvideo 的 tokens.css，全部界面只引用这里的值
QtObject {
    readonly property color bg: "#0e1518"
    readonly property color shell: "#10272d"
    readonly property color surface: "#151f23"
    readonly property color raised: "#1c292e"
    readonly property color hover: "#22333a"
    readonly property color selected: "#17383f"
    readonly property color border: "#2c3c43"
    readonly property color borderStrong: "#60757e"
    readonly property color text: "#e7eff1"
    readonly property color textMuted: "#a3b5bb"
    readonly property color disabled: "#7f9299"
    readonly property color primary: "#4cc3d4"
    readonly property color primaryInk: "#06181b"
    readonly property color success: "#55c98f"
    readonly property color warning: "#e8b04a"
    readonly property color danger: "#f47f78"
    readonly property color video: "#05090a"
    readonly property color scrim: "#c705090a"
    readonly property color segment: "#327a85"

    readonly property int textS: 12
    readonly property int textM: 14
    readonly property int textL: 16
    readonly property int textXl: 20
    readonly property int radiusS: 4
    readonly property int radiusM: 8
}
