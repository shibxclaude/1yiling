import QtQuick 2.12
import "."

// 选择日期：前一天、后一天，或直接输入
Row {
    id: root
    property int fieldHeight: 40
    spacing: 4
    function shift(days) {
        var p = app.playback.date.split("-"), d = new Date(p[0], p[1] - 1, p[2])
        d.setDate(d.getDate() + days)
        app.playback.date = Qt.formatDate(d, "yyyy-MM-dd")
    }
    GButton { height: root.fieldHeight; width: root.fieldHeight; text: "‹"; font.pixelSize: 20; Accessible.name: "前一天"; onClicked: root.shift(-1) }
    GField {
        id: field
        width: root.width - root.fieldHeight * 2 - 8
        fieldHeight: root.fieldHeight
        text: app.playback.date
        hint: "录像日期"
        input.horizontalAlignment: TextInput.AlignHCenter
        input.inputMethodHints: Qt.ImhDate

        onAccepted: { app.playback.date = text; reset() }
        input.onActiveFocusChanged: if (!input.activeFocus) { app.playback.date = text; reset() }
        function reset() { text = Qt.binding(function() { return app.playback.date }) }
    }
    GButton { height: root.fieldHeight; width: root.fieldHeight; text: "›"; font.pixelSize: 20; Accessible.name: "后一天"; enabled: app.playback.date < Qt.formatDate(new Date(), "yyyy-MM-dd"); onClicked: root.shift(1) }
}
