import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dlg
    modal: true
    palette: ApplicationWindow.window.palette
    anchors.centerIn: parent
    width: 440
    title: qsTr("Settings")
    standardButtons: Dialog.Close

    contentItem: ColumnLayout {
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Theme"); color: Theme.subtext; Layout.preferredWidth: 140 }
            ComboBox {
                Layout.fillWidth: true
                textRole: "label"; valueRole: "value"
                model: [
                    { label: qsTr("Follow system"), value: "system" },
                    { label: qsTr("Light"), value: "light" },
                    { label: qsTr("Dark"), value: "dark" }
                ]
                currentIndex: {
                    for (let i = 0; i < model.length; ++i)
                        if (model[i].value === Settings.theme) return i;
                    return 0;
                }
                onActivated: Settings.theme = currentValue
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Language"); color: Theme.subtext; Layout.preferredWidth: 140 }
            ComboBox {
                Layout.fillWidth: true
                textRole: "label"; valueRole: "value"
                model: [
                    { label: qsTr("System"), value: "system" },
                    { label: "English", value: "en" },
                    { label: "Français", value: "fr" },
                    { label: "简体中文", value: "zh_CN" },
                    { label: "日本語", value: "ja" },
                    { label: "繁體中文", value: "zh_TW" }
                ]
                currentIndex: {
                    for (let i = 0; i < model.length; ++i)
                        if (model[i].value === Settings.language) return i;
                    return 0;
                }
                onActivated: Settings.language = currentValue
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: qsTr("Group gap threshold (s)")
                color: Theme.subtext; Layout.preferredWidth: 140
                ToolTip.visible: gapHover.hovered
                ToolTip.text: qsTr("Fallback only: segments farther apart than this start a new video group. Internal camera markers take priority.")
                HoverHandler { id: gapHover }
            }
            SpinBox {
                from: 5; to: 3600; stepSize: 5
                value: Settings.gapThresholdSec
                onValueModified: Settings.gapThresholdSec = value
            }
        }

        Switch {
            text: qsTr("Mute audio at ≥4x speed")
            checked: Settings.muteFast
            onToggled: Settings.muteFast = checked
        }

        Label {
            Layout.fillWidth: true
            color: Theme.subtext; font.pixelSize: 11
            wrapMode: Text.WordWrap
            text: qsTr("Shortcuts: Space play/pause · I/O mark in/out · ←/→ ±5s · 1/2/4/6/8/9/0 speed (9=15x, 0=20x) · Esc clear marks")
        }
    }
}