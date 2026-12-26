import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform

ApplicationWindow {
    id: win
    width: 1280; height: 780
    minimumWidth: 1024; minimumHeight: 640
    visible: true
    title: "xInstaEasyExport"
    color: Theme.bg

    // Drive every Qt Quick Control (buttons, combos, inputs, popups) from Theme,
    // so dark mode never falls back to the Basic style's light default palette.
    palette.window: Theme.panel
    palette.windowText: Theme.text
    palette.base: Theme.card
    palette.alternateBase: Theme.cardSel
    palette.text: Theme.text
    palette.button: Theme.button
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: "#ffffff"
    palette.placeholderText: Theme.subtext
    palette.mid: Theme.border
    palette.dark: Theme.border
    palette.light: Theme.hover
    palette.midlight: Theme.dark ? "#3a3a3f" : "#ececee"
    palette.shadow: "#000000"
    palette.toolTipBase: Theme.panel
    palette.toolTipText: Theme.text
    palette.disabled.windowText: Theme.subtext
    palette.disabled.text: Theme.subtext
    palette.disabled.buttonText: Theme.subtext
    palette.disabled.button: Theme.dark ? "#28282c" : "#eceef1"
    palette.disabled.highlight: Theme.dark ? "#3a4150" : "#c9ced6"
    palette.disabled.highlightedText: Theme.subtext
    palette.disabled.base: Theme.dark ? "#20242e" : "#f2f3f5"
    palette.disabled.placeholderText: Theme.subtext

    function notify(m, err, autoHide) { exportToast.notify(m, err, autoHide); }

    Platform.FolderDialog {
        id: folderDlg
        onAccepted: Library.openFolder(decodeURIComponent(folder.toString().replace("file://", "")))
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.pad; anchors.rightMargin: Theme.pad
            spacing: Theme.pad
            Label { text: qsTr("Source:"); color: Theme.subtext }
            ComboBox {
                id: sourceBox
                Layout.preferredWidth: 320
                model: Library.sources
                enabled: Library.sources.length > 0
                displayText: Library.currentSource.length > 0 ? Library.currentSource : qsTr("(none)")
                onActivated: Library.openFolder(currentText)
            }
            Label {
                text: Library.storageText
                visible: Library.storageText.length > 0
                color: Theme.subtext
                font.pixelSize: 12
                font.family: Qt.platform.os === "osx" ? "Menlo" : "monospace"
                ToolTip.visible: storageHover.hovered
                ToolTip.text: qsTr("Card storage: used / total")
                HoverHandler { id: storageHover }
            }
            Button { text: qsTr("Open Folder…"); onClicked: folderDlg.open() }
            BusyIndicator { running: Library.scanning; implicitWidth: 24; implicitHeight: 24 }
            Item { Layout.fillWidth: true }
            Button {
                text: Theme.dark ? "☀" : "☾"
                flat: true
                onClicked: Settings.theme = Theme.dark ? "light" : "dark"
                ToolTip.visible: hovered; ToolTip.text: qsTr("Toggle theme")
            }
            ComboBox {
                id: langBox
                Layout.preferredWidth: 130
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
            Button { text: qsTr("Settings"); onClicked: settingsDlg.open() }
            Button {
                objectName: "tasksBtn"
                text: Tasks.activeCount > 0 ? qsTr("Tasks (%1)").arg(Tasks.activeCount) : qsTr("Tasks")
                onClicked: taskDrawer.open()
            }
        }
    }

    SplitView {
        anchors.fill: parent
        orientation: Qt.Horizontal
        handle: Rectangle {
            implicitWidth: 4
            color: SplitHandle.pressed ? Theme.accent : Theme.border
        }
        GroupList {
            SplitView.preferredWidth: 300
            SplitView.minimumWidth: 220
        }
        PlayerPane {
            SplitView.fillWidth: true
            SplitView.minimumWidth: 480
        }
    }

    // export/delete toast (top-right, auto-hides; never covers player controls)
    Rectangle {
        id: exportToast
        property string msg: ""
        property bool isError: false
        function notify(m, err, autoHide) {
            msg = m; isError = err;
            if (autoHide) toastHide.restart(); else toastHide.stop();
        }
        visible: msg.length > 0
        anchors.right: parent.right; anchors.top: parent.top
        anchors.margins: Theme.pad
        width: 360; height: toastCol.height + 20; radius: Theme.radius
        color: Theme.panel
        border.color: isError ? Theme.danger : Theme.border
        z: 100
        ColumnLayout {
            id: toastCol
            anchors.left: parent.left; anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 10
            spacing: 4
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: exportToast.msg; color: exportToast.isError ? Theme.danger : Theme.text
                    elide: Text.ElideMiddle; Layout.fillWidth: true
                    wrapMode: Text.Wrap
                }
                Button {
                    text: qsTr("Cancel"); flat: true
                    visible: Exporter.busy
                    onClicked: Exporter.cancel()
                }
                Button {
                    text: "✕"; flat: true
                    visible: !Exporter.busy
                    onClicked: exportToast.msg = ""
                }
            }
            ProgressBar {
                Layout.fillWidth: true
                value: Exporter.progress
                visible: Exporter.busy
            }
        }
        Timer {
            id: toastHide
            interval: 5000
            onTriggered: if (!Exporter.busy) exportToast.msg = ""
        }
    }

    SettingsDialog { id: settingsDlg }
    TaskDrawer { id: taskDrawer }

    Connections {
        target: Library
        function onDeleteFinished(ok, removed, error) {
            if (ok) exportToast.notify(qsTr("Deleted %1 files").arg(removed), false, true);
            else exportToast.notify(error, true, false);
        }
    }

    Connections {
        target: Exporter
        function onBusyChanged() {
            if (Exporter.busy) {
                exportToast.isError = false;
                exportToast.msg = qsTr("Exporting…");
                toastHide.stop();
            }
        }
        function onFinished(ok, outPath, error) {
            if (ok) {
                exportToast.isError = false;
                exportToast.msg = qsTr("Exported: %1").arg(outPath);
                toastHide.restart();
            } else if (error.length > 0) {
                exportToast.isError = true;
                exportToast.msg = qsTr("Export failed: %1").arg(error);
            }
        }
    }
}