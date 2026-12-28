// Hook OS - نص موحّد (عنوان أو وصف) بألوان الوضع الفاتح/الغامق
import QtQuick
import QtQuick.Layouts

Text {
    property color textColor: "#1d1d1b"
    property color subColor: "#6b6455"
    property bool sub: false
    color: sub ? subColor : textColor
    font.family: "Noto Sans Arabic"
    font.pixelSize: sub ? 14 : 16
    font.weight: sub ? Font.Normal : Font.DemiBold
    wrapMode: Text.WordWrap
    Layout.fillWidth: true
    Layout.maximumWidth: 760
}
