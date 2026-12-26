import QtQuick
import QtQuick.Templates as T

T.ScrollBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)
    padding: 2
    visible: control.policy !== T.ScrollBar.AlwaysOff && control.size < 1.0
    minimumSize: 0.08
    contentItem: Rectangle {
        implicitWidth: 6; implicitHeight: 6
        radius: 3
        color: control.pressed ? Qt.darker(control.palette.mid, 1.3)
             : control.hovered ? control.palette.mid : control.palette.midlight
        opacity: control.hovered || control.pressed ? 0.95 : 0.6
        Behavior on opacity { NumberAnimation { duration: 120 } }
    }
    background: Item {}
}