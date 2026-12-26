import QtQuick
import QtQuick.Templates as T

T.ToolBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)
    leftPadding: 12; rightPadding: 12; topPadding: 8; bottomPadding: 8
    spacing: 10
    background: Rectangle {
        color: control.palette.window
        Rectangle {
            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
            height: 1
            color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                           control.palette.windowText.b, 0.08)
        }
    }
}