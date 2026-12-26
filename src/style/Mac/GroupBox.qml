import QtQuick
import QtQuick.Templates as T

T.GroupBox {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding,
                            implicitLabelWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding
                             + (implicitLabelHeight > 0 ? implicitLabelHeight + spacing : 0))
    padding: 12
    spacing: 8
    label: Text {
        x: control.leftPadding
        width: control.availableWidth
        text: control.title
        font: control.font
        color: control.palette.windowText
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 10
        color: control.palette.window
        border.width: 1
        border.color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.08)
    }
}