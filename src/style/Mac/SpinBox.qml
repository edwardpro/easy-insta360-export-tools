import QtQuick
import QtQuick.Templates as T

T.SpinBox {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentItem.implicitWidth + 2 * (up.implicitWidth + leftPadding + rightPadding))
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             up.implicitHeight + down.implicitHeight + topPadding + bottomPadding)
    leftPadding: 10; rightPadding: 10; topPadding: 6; bottomPadding: 6
    spacing: 4
    up.indicator: Rectangle {
        x: control.width - width - 4
        y: 4
        height: (control.height - 8) / 2
        width: 22
        radius: 4
        color: control.up.pressed ? Qt.darker(control.palette.button, 1.12)
             : control.up.hovered ? Qt.lighter(control.palette.button, 1.08) : "transparent"
        Text { anchors.centerIn: parent; text: "+"; color: control.palette.buttonText; font.pixelSize: 13 }
    }
    down.indicator: Rectangle {
        x: control.width - width - 4
        y: control.height - height - 4
        height: (control.height - 8) / 2
        width: 22
        radius: 4
        color: control.down.pressed ? Qt.darker(control.palette.button, 1.12)
             : control.down.hovered ? Qt.lighter(control.palette.button, 1.08) : "transparent"
        Text { anchors.centerIn: parent; text: "−"; color: control.palette.buttonText; font.pixelSize: 13 }
    }
    contentItem: TextInput {
        text: control.displayText
        font: control.font
        color: control.palette.text
        selectionColor: control.palette.highlight
        selectedTextColor: control.palette.highlightedText
        horizontalAlignment: Qt.AlignHCenter
        verticalAlignment: Qt.AlignVCenter
        readOnly: !control.editable
        validator: control.validator
        inputMethodHints: Qt.ImhDigitsOnly
    }
    background: Rectangle {
        implicitWidth: 110; implicitHeight: 30
        radius: 7
        color: control.palette.base
        border.width: 1
        border.color: control.activeFocus ? control.palette.highlight
                    : Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.10)
    }
}