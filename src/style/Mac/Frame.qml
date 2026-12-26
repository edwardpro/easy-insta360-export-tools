import QtQuick
import QtQuick.Templates as T

T.Frame {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)
    padding: 12
    background: Rectangle {
        radius: 10
        color: control.palette.window
        border.width: 1
        border.color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.08)
    }
}