import QtQuick
import QtQuick.Templates as T

T.ProgressBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)
    leftPadding: 0; rightPadding: 0; topPadding: 4; bottomPadding: 4
    contentItem: Item {
        implicitWidth: 160; implicitHeight: 6
        Rectangle {
            anchors.fill: parent
            radius: 3
            color: Qt.darker(control.palette.midlight, 1.1)
            Rectangle {
                width: control.position * parent.width
                height: parent.height
                radius: 3
                color: control.palette.highlight
                Behavior on width { NumberAnimation { duration: 120 } }
            }
        }
    }
    background: Item {}
}