import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform

Dialog {
    id: dlg
    objectName: "exportDlg"
    // plain types only — C++ gadgets must not round-trip through QML var properties
    property string identify: ""
    property int sourceHeight: 1080
    property real sourceFps: 0
    property string startDate: ""
    property real inMs: 0
    property real outMs: 0
    modal: true
    palette: ApplicationWindow.window.palette
    anchors.centerIn: parent
    width: 540
    title: qsTr("Export Clip")
    standardButtons: Dialog.Ok | Dialog.Cancel

    Platform.FolderDialog {
        id: dirDlg
        onAccepted: dirEdit.text = decodeURIComponent(folder.toString().replace("file://", ""))
    }

    onAboutToShow: {
        dirEdit.text = Settings.lastExportDir;
        const len = outMs - inMs;
        nameEdit.text = Exporter.suggestFileName(startDate, len);
        resBox.model = Exporter.resolutionOptions(sourceHeight);
        resBox.currentIndex = 0;
    }

    function fmt(ms) {
        const s = Math.floor(ms / 1000);
        const p = n => String(n).padStart(2, "0");
        return p(Math.floor(s / 3600)) + ":" + p(Math.floor(s % 3600 / 60)) + ":" + p(s % 60);
    }

    contentItem: ColumnLayout {
        spacing: 12

        // 1. selection info
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: selInfo.height + 16
            radius: Theme.radius; color: Theme.card; border.color: Theme.border
            Label {
                id: selInfo
                anchors.left: parent.left; anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 10
                color: Theme.text
                text: qsTr("Selection: %1 → %2   (%3 s)")
                        .arg(fmt(inMs)).arg(fmt(outMs)).arg(Math.round((outMs - inMs) / 1000))
            }
        }

        // 2. directory
        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Folder"); color: Theme.subtext; Layout.preferredWidth: 90 }
            TextField { id: dirEdit; objectName: "exportDirEdit"; Layout.fillWidth: true }
            Button { text: qsTr("Browse…"); onClicked: dirDlg.open() }
        }

        // 3. filename
        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("File name"); color: Theme.subtext; Layout.preferredWidth: 90 }
            TextField { id: nameEdit; objectName: "exportNameEdit"; Layout.fillWidth: true }
        }

        // 4. resolution ladder
        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Resolution"); color: Theme.subtext; Layout.preferredWidth: 90 }
            ComboBox {
                id: resBox
                Layout.fillWidth: true
                textRole: "label"; valueRole: "height"
            }
        }

        // 5. fps hint (read-only, source kept)
        Label {
            Layout.fillWidth: true
            color: Theme.subtext
            text: qsTr("Actual frame rate: %1 fps — export keeps the source frame rate")
                    .arg(Math.round(dlg.sourceFps))
        }
        Label {
            Layout.fillWidth: true
            visible: resBox.currentValue === 0
            color: Theme.subtext; font.pixelSize: 11
            wrapMode: Text.WordWrap
            text: qsTr("Source resolution = lossless stream copy; cut points snap to keyframes (a few seconds of deviation may show).")
        }

        // 6. advanced (collapsed by default)
        Button {
            flat: true
            text: adv.visible ? qsTr("Advanced ▾") : qsTr("Advanced ▸")
            onClicked: adv.visible = !adv.visible
        }
        ColumnLayout {
            id: adv
            visible: false
            Layout.fillWidth: true
            spacing: 10
            RowLayout {
                Layout.fillWidth: true
                Label { text: qsTr("Quality"); color: Theme.subtext; Layout.preferredWidth: 90 }
                ComboBox {
                    id: qualityBox
                    Layout.fillWidth: true
                    textRole: "label"; valueRole: "value"
                    model: [
                        { label: qsTr("High"), value: 0 },
                        { label: qsTr("Default"), value: 1 },
                        { label: qsTr("Low"), value: 2 }
                    ]
                    currentIndex: 1
                }
            }
            CheckBox {
                id: copyAudioBox
                text: qsTr("Copy audio stream without re-encoding")
                checked: true
            }
        }
    }

    onAccepted: {
        Settings.lastExportDir = dirEdit.text;
        Exporter.startExportByIdentify(identify, inMs, outMs, dirEdit.text, nameEdit.text,
                                       resBox.currentValue, qualityBox.currentValue,
                                       copyAudioBox.checked);
    }
}