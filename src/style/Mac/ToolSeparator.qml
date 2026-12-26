import QtQuick
import QtQuick.Templates as T

T.ToolSeparator {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)
    padding: 4
    contentItem: Rectangle {
        implicitWidth: control.horizontal ? 1 : 16
        implicitHeight: control.horizontal ? 16 : 1
        color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                       control.palette.windowText.b, 0.10)
    }
}