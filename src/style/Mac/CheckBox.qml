import QtQuick
import QtQuick.Templates as T

T.CheckBox {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             implicitIndicatorHeight + topPadding + bottomPadding)
    leftPadding: 0; rightPadding: 0; topPadding: 6; bottomPadding: 6
    spacing: 8
    indicator: Rectangle {
        implicitWidth: 18; implicitHeight: 18
        x: control.leftPadding
        y: (control.height - height) / 2
        radius: 5
        color: control.checked ? control.palette.highlight : control.palette.base
        border.width: 1
        border.color: control.checked ? control.palette.highlight
                    : Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.18)
        Text {
            anchors.centerIn: parent
            text: "✓"
            font.pixelSize: 12; font.bold: true
            color: control.palette.highlightedText
            visible: control.checked
        }
    }
    contentItem: Text {
        leftPadding: control.indicator.width + control.spacing
        text: control.text
        font: control.font
        color: control.enabled ? control.palette.windowText : control.palette.disabled.windowText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}