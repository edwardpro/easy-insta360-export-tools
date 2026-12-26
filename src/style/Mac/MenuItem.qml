import QtQuick
import QtQuick.Templates as T

T.MenuItem {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)
    leftPadding: 12; rightPadding: 12; topPadding: 7; bottomPadding: 7
    spacing: 8
    icon.width: 16; icon.height: 16
    contentItem: Text {
        text: control.text
        font: control.font
        color: control.highlighted ? control.palette.highlightedText
             : control.enabled ? control.palette.windowText : control.palette.disabled.windowText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        implicitHeight: 30
        radius: 6
        color: control.highlighted ? control.palette.highlight : "transparent"
    }
}