import QtQuick
import QtQuick.Templates as T
import QtQuick.Effects

T.Menu {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)
    padding: 5
    overlap: 2
    delegate: MenuItem {}
    background: Rectangle {
        implicitWidth: 180
        radius: 9
        color: control.palette.window
        border.width: 1
        border.color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.10)
        layer.enabled: true
        layer.effect: MultiEffect { shadowEnabled: true; shadowBlur: 0.55; shadowColor: "#58000000"; shadowVerticalOffset: 5 }
    }
    T.Overlay.modal: Rectangle { color: "transparent" }
}