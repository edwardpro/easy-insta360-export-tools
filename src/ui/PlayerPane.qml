import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

Rectangle {
    color: Theme.bg

    ExportDialog { id: exportDlg }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- video area ----
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "black"
            VideoOutput {
                id: videoOut
                anchors.fill: parent
                fillMode: VideoOutput.PreserveAspectFit
                Component.onCompleted: Playback.setVideoSink(videoOut.videoSink)
            }
            Label {
                anchors.centerIn: parent
                visible: !Playback.loaded
                text: qsTr("Select a video on the left to preview")
                color: "#888"
            }
            // speed badge
            Rectangle {
                visible: Playback.rate > 1.0
                anchors.top: parent.top; anchors.right: parent.right
                anchors.margins: 10
                radius: 6; color: "#aa000000"
                width: rateBadge.width + 14; height: rateBadge.height + 8
                Label { id: rateBadge; anchors.centerIn: parent; text: Playback.rate + "x"; color: "white" }
            }
        }

        // ---- timeline ----
        TimelineBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            Layout.leftMargin: Theme.pad; Layout.rightMargin: Theme.pad
        }

        // ---- controls ----
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            Layout.leftMargin: Theme.pad; Layout.rightMargin: Theme.pad
            spacing: 10

            Button {
                text: Playback.playing ? "⏸" : "▶"
                enabled: Playback.loaded
                font.pixelSize: 18
                onClicked: Playback.toggle()
            }
            Label {
                color: Theme.text; font.family: Qt.platform.os === "osx" ? "Menlo" : "monospace"; font.pixelSize: 13
                text: fmt(Playback.positionMs) + " / " + fmt(Playback.durationMs)
                function fmt(ms) {
                    const s = Math.floor(ms / 1000);
                    const p = n => String(n).padStart(2, "0");
                    return p(Math.floor(s / 3600)) + ":" + p(Math.floor(s % 3600 / 60)) + ":" + p(s % 60);
                }
            }
            Label { text: qsTr("Speed"); color: Theme.subtext }
            ComboBox {
                id: rateBox
                Layout.preferredWidth: 84
                model: [1, 2, 4, 6, 8, 15, 20]
                currentIndex: model.indexOf(Playback.rate) >= 0 ? model.indexOf(Playback.rate) : 0
                displayText: currentText + "x"
                delegate: ItemDelegate {
                    required property var modelData
                    text: modelData + "x"
                    width: rateBox.width
                }
                onActivated: Playback.setRate(Number(currentText))
            }
            Label { text: "🔊"; color: Theme.subtext }
            Slider {
                id: volSlider
                Layout.preferredWidth: 90
                from: 0; to: 1
                value: Playback.volume
                onMoved: Playback.volume = value
            }
            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Mark In [I]")
                enabled: Playback.loaded
                onClicked: Playback.markIn()
            }
            Button {
                text: qsTr("Mark Out [O]")
                enabled: Playback.loaded
                onClicked: Playback.markOut()
            }
            Button {
                text: "✕"
                visible: Playback.hasMarks || Playback.inMs >= 0 || Playback.outMs >= 0
                flat: true
                ToolTip.visible: hovered; ToolTip.text: qsTr("Clear marks")
                onClicked: Playback.clearMarks()
            }
            Button {
                objectName: "exportBtn"
                text: qsTr("Export ⬆")
                enabled: Playback.loaded
                highlighted: true
                onClicked: {
                    const rec = Playback.recording();
                    exportDlg.identify = rec.identify;
                    exportDlg.sourceHeight = rec.sourceHeight;
                    exportDlg.sourceFps = rec.sourceFps;
                    exportDlg.startDate = rec.start ? Qt.formatDateTime(rec.start, "yyyyMMdd") : "";
                    // single mark = open-ended range; no marks = whole recording
                    const hasIn = Playback.inMs >= 0;
                    const hasOut = Playback.outMs >= 0;
                    exportDlg.inMs = hasIn ? Playback.inMs : 0;
                    exportDlg.outMs = hasOut ? Playback.outMs : Playback.durationMs;
                    if (hasIn && hasOut && Playback.outMs <= Playback.inMs) {
                        exportDlg.inMs = 0;
                        exportDlg.outMs = Playback.durationMs;
                    }
                    exportDlg.open();
                }
            }
        }
    }

    // ---- shortcuts ----
    Shortcut { sequence: "Space"; onActivated: if (Playback.loaded) Playback.toggle() }
    Shortcut { sequence: "I"; onActivated: if (Playback.loaded) Playback.markIn() }
    Shortcut { sequence: "O"; onActivated: if (Playback.loaded) Playback.markOut() }
    Shortcut { sequence: "Escape"; onActivated: Playback.clearMarks() }
    Shortcut { sequence: "Left"; onActivated: Playback.seek(Math.max(0, Playback.positionMs - 5000)) }
    Shortcut { sequence: "Right"; onActivated: Playback.seek(Math.min(Playback.durationMs, Playback.positionMs + 5000)) }
    Shortcut { sequence: "1"; onActivated: Playback.setRate(1) }
    Shortcut { sequence: "2"; onActivated: Playback.setRate(2) }
    Shortcut { sequence: "4"; onActivated: Playback.setRate(4) }
    Shortcut { sequence: "6"; onActivated: Playback.setRate(6) }
    Shortcut { sequence: "8"; onActivated: Playback.setRate(8) }
    Shortcut { sequence: "9"; onActivated: Playback.setRate(15) }
    Shortcut { sequence: "0"; onActivated: Playback.setRate(20) }
}