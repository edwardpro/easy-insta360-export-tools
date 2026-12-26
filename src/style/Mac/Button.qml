import QtQuick
import QtQuick.Templates as T
import QtQuick.Effects

T.Button {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)
    leftPadding: 14; rightPadding: 14; topPadding: 7; bottomPadding: 7
    spacing: 6
    icon.width: 16; icon.height: 16

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.highlighted ? control.palette.highlightedText
             : control.enabled ? control.palette.buttonText : control.palette.disabled.buttonText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 80; implicitHeight: 30
        radius: 7
        color: control.flat ? "transparent"
             : control.highlighted ? (control.down ? Qt.darker(control.palette.highlight, 1.15) : control.palette.highlight)
             : control.down ? Qt.darker(control.palette.button, 1.12)
             : control.hovered ? Qt.lighter(control.palette.button, 1.08)
             : control.palette.button
        border.width: control.flat ? 0 : 1
        border.color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.10)
        opacity: control.enabled ? 1.0 : 0.6
        layer.enabled: control.enabled && !control.flat
        layer.effect: MultiEffect {
            shadowEnabled: true
            shadowBlur: 0.22
            shadowColor: "#28000000"
            shadowVerticalOffset: 1
        }
    }
}