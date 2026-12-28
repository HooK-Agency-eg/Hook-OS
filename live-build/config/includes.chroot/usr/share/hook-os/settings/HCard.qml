// Hook OS - كارت إعدادات (خلفية + حدود + محتوى مرتب عموديًا)
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: card
    property color cardColor: "#fffef7"
    property color lineColor: "#e7dcc6"
    default property alias content: inner.data
    Layout.fillWidth: true
    implicitHeight: inner.implicitHeight + 40
    radius: 18
    color: cardColor
    border.color: lineColor
    border.width: 1
    ColumnLayout {
        id: inner
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 20
        spacing: 12
    }
}
