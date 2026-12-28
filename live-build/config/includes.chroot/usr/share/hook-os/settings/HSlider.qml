// Hook OS - شريط تمرير (صوت / إضاءة) بألوان Hook
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Slider {
    id: s
    property color accent: "#fe502d"
    property color trackCol: "#e8dfcc"
    from: 0
    to: 100
    stepSize: 1
    implicitHeight: 36
    Layout.fillWidth: true
    Layout.maximumWidth: 620
    background: Rectangle {
        x: s.leftPadding
        y: s.topPadding + s.availableHeight / 2 - height / 2
        width: s.availableWidth
        height: 8
        radius: 4
        color: s.trackCol
        Rectangle {
            width: s.visualPosition * parent.width
            height: parent.height
            radius: 4
            color: s.accent
        }
    }
    handle: Rectangle {
        x: s.leftPadding + s.visualPosition * (s.availableWidth - width)
        y: s.topPadding + s.availableHeight / 2 - height / 2
        width: 24
        height: 24
        radius: 12
        color: "#fffef7"
        border.color: s.accent
        border.width: 5
    }
}
