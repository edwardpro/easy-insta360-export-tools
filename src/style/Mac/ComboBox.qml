import QtQuick
import QtQuick.Templates as T
import QtQuick.Effects

T.ComboBox {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             implicitIndicatorHeight + topPadding + bottomPadding)
    leftPadding: 12; rightPadding: 30; topPadding: 6; bottomPadding: 6
    spacing: 6
    delegate: T.ItemDelegate {
        width: ListView.view.width
        height: 30
        leftPadding: 12; rightPadding: 12
        contentItem: Text {
            text: control.textRole ? (Array.isArray(control.model) ? modelData[control.textRole] : model[control.textRole]) : modelData
            color: control.palette.text
            font: control.font
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 5
            color: highlighted ? control.palette.highlight : "transparent"
            opacity: highlighted ? 0.9 : 1
        }
        highlighted: control.highlightedIndex === index
    }
    indicator: Text {
        x: control.width - width - 10
        y: (control.height - height) / 2
        text: "⌄"
        font.pixelSize: 14
        color: control.palette.buttonText
    }
    contentItem: Text {
        text: control.displayText
        font: control.font
        color: control.enabled ? control.palette.buttonText : control.palette.disabled.buttonText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        implicitWidth: 120; implicitHeight: 30
        radius: 7
        color: control.down ? Qt.darker(control.palette.button, 1.08)
             : control.hovered ? Qt.lighter(control.palette.button, 1.06) : control.palette.button
        border.width: 1
        border.color: control.activeFocus ? control.palette.highlight
                    : Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                              control.palette.windowText.b, 0.10)
        layer.enabled: control.enabled
        layer.effect: MultiEffect { shadowEnabled: true; shadowBlur: 0.18; shadowColor: "#20000000"; shadowVerticalOffset: 1 }
    }
    popup: T.Popup {
        y: control.height + 4
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 300)
        padding: 4
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
        }
        background: Rectangle {
            radius: 8
            color: control.palette.window
            border.width: 1
            border.color: Qt.rgba(control.palette.windowText.r, control.palette.windowText.g,
                                  control.palette.windowText.b, 0.10)
            layer.enabled: true
            layer.effect: MultiEffect { shadowEnabled: true; shadowBlur: 0.5; shadowColor: "#50000000"; shadowVerticalOffset: 4 }
        }
    }
}