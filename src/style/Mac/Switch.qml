import QtQuick
import QtQuick.Templates as T
import QtQuick.Effects

T.Switch {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             implicitIndicatorHeight + topPadding + bottomPadding)
    leftPadding: 0; rightPadding: 0; topPadding: 6; bottomPadding: 6
    spacing: 10
    indicator: Rectangle {
        implicitWidth: 40; implicitHeight: 24
        x: control.leftPadding
        y: (control.height - height) / 2
        radius: 12
        color: control.checked ? control.palette.highlight : Qt.darker(control.palette.midlight, 1.1)
        Behavior on color { ColorAnimation { duration: 120 } }
        Rectangle {
            width: 20; height: 20; radius: 10
            y: 2
            x: control.checked ? parent.width - width - 2 : 2
            Behavior on x { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
            color: "#ffffff"
            layer.enabled: true
            layer.effect: MultiEffect { shadowEnabled: true; shadowBlur: 0.2; shadowColor: "#40000000"; shadowVerticalOffset: 1 }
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