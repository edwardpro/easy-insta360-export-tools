import QtQuick
import QtQuick.Templates as T
import QtQuick.Effects

T.Dialog {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding,
                            implicitHeaderWidth, implicitFooterWidth)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding
                             + (implicitHeaderHeight > 0 ? implicitHeaderHeight + spacing : 0)
                             + (implicitFooterHeight > 0 ? implicitFooterHeight + spacing : 0))
    leftPadding: 18; rightPadding: 18; topPadding: 14; bottomPadding: 14
    spacing: 12
    background: Rectangle {
        radius: 12
        color: control.palette.window
        border.width: 1
        border.color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.10)
        layer.enabled: true
        layer.effect: MultiEffect { shadowEnabled: true; shadowBlur: 0.7; shadowColor: "#60000000"; shadowVerticalOffset: 8 }
    }
    header: Rectangle {
        visible: control.title.length > 0
        color: "transparent"
        implicitHeight: headerText.height + 24
        Text {
            id: headerText
            anchors.left: parent.left; anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 18; anchors.rightMargin: 18; anchors.topMargin: 14
            text: control.title
            font.pixelSize: 14; font.bold: true
            color: control.palette.windowText
            elide: Text.ElideRight
        }
        Rectangle {
            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
            height: 1
            color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                           control.palette.windowText.b, 0.08)
        }
    }
    footer: T.DialogButtonBox {
        visible: count > 0
        padding: 12
        spacing: 10
        alignment: Qt.AlignRight
        background: Rectangle {
            color: "transparent"
            Rectangle {
                anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                height: 1
                color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                               control.palette.windowText.b, 0.08)
            }
        }
    }
    T.Overlay.modal: Rectangle { color: Qt.rgba(0, 0, 0, 0.35) }
    T.Overlay.modeless: Rectangle { color: Qt.rgba(0, 0, 0, 0.12) }
}