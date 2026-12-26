pragma Singleton
import QtQuick

QtObject {
    property string mode: Settings.theme
    readonly property bool systemDark: Qt.styleHints.colorScheme === Qt.Dark
    readonly property bool dark: mode === "dark" || (mode === "system" && systemDark)

    // macOS-style warm neutral system, hairline separators, soft shadows
    readonly property color bg:       dark ? "#1e1e20" : "#f5f5f7"
    readonly property color panel:    dark ? "#232326" : "#ffffff"
    readonly property color card:     dark ? "#2a2a2e" : "#ffffff"
    readonly property color cardSel:  dark ? "#333338" : "#e9f0fe"
    readonly property color text:     dark ? "#f5f5f7" : "#1d1d1f"
    readonly property color subtext:  dark ? "#98989d" : "#6e6e73"
    readonly property color accent:   dark ? "#0a84ff" : "#007aff"
    readonly property color border:   dark ? "#333338" : "#d9d9de"
    readonly property color hairline: dark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(0, 0, 0, 0.08)
    readonly property color button:   dark ? "#323236" : "#ffffff"
    readonly property color hover:    dark ? "#3c3c41" : "#f2f2f4"
    readonly property color pressed:  dark ? "#2a2a2e" : "#e8e8ea"
    readonly property color danger:   dark ? "#ff453a" : "#ff3b30"
    readonly property color warn:     dark ? "#ffd60a" : "#ff9f0a"
    readonly property color mark:     accent
    readonly property int radius: 10
    readonly property int pad: 12
}