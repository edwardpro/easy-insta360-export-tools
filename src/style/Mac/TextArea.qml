import QtQuick
import QtQuick.Templates as T

T.TextArea {
    id: control
    implicitWidth: 200
    implicitHeight: 80
    leftPadding: 10; rightPadding: 10; topPadding: 8; bottomPadding: 8
    color: control.palette.text
    placeholderTextColor: control.palette.placeholderText
    selectionColor: control.palette.highlight
    selectedTextColor: control.palette.highlightedText
    background: Rectangle {
        implicitWidth: 200; implicitHeight: 80
        radius: 6
        color: control.palette.base
        border.width: 1
        border.color: control.activeFocus ? control.palette.highlight
                    : Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.10)
    }
}