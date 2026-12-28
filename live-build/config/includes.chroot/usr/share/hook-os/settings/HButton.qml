// Hook OS - زر موحّد بألوان Hook (مستخدم في مركز الإعدادات)
import QtQuick

Rectangle {
    id: btn
    property string text: ""
    property bool primary: false
    property bool active: false
    property bool enabledBtn: true
    property color accent: "#fe502d"
    property color textColor: "#1d1d1b"
    property color borderCol: "#e7dcc6"
    property color fillCol: "#fffef7"
    property int fontSize: 15
    signal clicked()
    implicitWidth: labelTxt.implicitWidth + 40
    implicitHeight: 42
    radius: 12
    color: !enabledBtn ? fillCol : ((primary || active) ? accent : (ma.pressed ? Qt.rgba(0.996, 0.314, 0.176, 0.12) : fillCol))
    border.width: (primary || active) ? 0 : 1
    border.color: borderCol
    opacity: enabledBtn ? 1 : 0.45
    Text {
        id: labelTxt
        anchors.centerIn: parent
        text: btn.text
        color: (btn.primary || btn.active) ? "#fffdef" : btn.textColor
        font.family: "Noto Sans Arabic"
        font.pixelSize: btn.fontSize
        font.weight: Font.DemiBold
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        enabled: btn.enabledBtn
        onClicked: btn.clicked()
    }
}
