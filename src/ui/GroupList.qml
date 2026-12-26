import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    objectName: "groupList"
    color: Theme.panel
    ListView {
        id: list
        objectName: "groupListView"
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8
        clip: true
        model: Library.model
        currentIndex: -1
        ScrollBar.vertical: ScrollBar {}

        delegate: Rectangle {
            id: card
            required property int index
            required property string identify
            required property string durationText
            required property string dateText
            required property int segmentCount
            required property string thumbnail
            required property bool complete
            required property bool exportable
            required property bool missingLrv
            width: ListView.view.width
            height: thumb.height + info.height + Theme.pad * 2 + 4
            radius: Theme.radius
            color: ListView.isCurrentItem ? Theme.cardSel : Theme.card
            border.color: ListView.isCurrentItem ? Theme.accent : Theme.border
            border.width: 1

            Column {
                anchors.fill: parent
                anchors.margins: Theme.pad
                spacing: 6
                Image {
                    id: thumb
                    width: parent.width
                    height: width * 9 / 16
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    source: card.thumbnail.length > 0 ? "file://" + card.thumbnail : ""
                    Rectangle {
                        anchors.fill: parent
                        visible: parent.status !== Image.Ready
                        color: Theme.dark ? "#2a2e37" : "#e9ebee"
                        Label {
                            anchors.centerIn: parent
                            text: "🎬"; font.pixelSize: 28
                            color: Theme.subtext
                        }
                    }
                    Rectangle {
                        anchors.right: parent.right; anchors.bottom: parent.bottom
                        anchors.margins: 6
                        radius: 4; color: "#cc000000"
                        width: durLabel.width + 10; height: durLabel.height + 4
                        Label {
                            id: durLabel
                            anchors.centerIn: parent
                            text: card.durationText
                            color: "white"; font.pixelSize: 12; font.family: Qt.platform.os === "osx" ? "Menlo" : "monospace"
                        }
                    }
                }
                Column {
                    id: info
                    width: parent.width
                    spacing: 2
                    RowLayout {
                        width: parent.width
                        Label {
                            text: card.dateText
                            color: Theme.text; font.pixelSize: 13
                            elide: Text.ElideRight; Layout.fillWidth: true
                        }
                        Label {
                            text: qsTr("%1 segments").arg(card.segmentCount)
                            color: Theme.subtext; font.pixelSize: 11
                        }
                    }
                    RowLayout {
                        width: parent.width
                        spacing: 6
                        Label {
                            visible: !card.complete
                            text: qsTr("missing segments"); color: Theme.warn; font.pixelSize: 11
                        }
                        Label {
                            visible: !card.exportable
                            text: qsTr("preview only"); color: Theme.danger; font.pixelSize: 11
                        }
                        Label {
                            visible: card.missingLrv
                            text: qsTr("no proxy"); color: Theme.subtext; font.pixelSize: 11
                        }
                        Item { Layout.fillWidth: true }
                    }
                }
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onClicked: (mouse) => {
                    list.currentIndex = card.index;
                    // right-click OR Ctrl+click (macOS convention) opens the menu
                    const isContext = mouse.button === Qt.RightButton
                        || (mouse.button === Qt.LeftButton && (mouse.modifiers & Qt.ControlModifier));
                    if (isContext) {
                        ctxMenu.targetIdentify = card.identify;
                        ctxMenu.popup();
                    } else {
                        Playback.setRecording(Library.model.get(card.index));
                    }
                }
            }
        }

        Label {
            anchors.centerIn: parent
            visible: Library.model.count === 0 && !Library.scanning
            text: qsTr("Insert an Insta360 SD card\nor open a folder")
            horizontalAlignment: Text.AlignHCenter
            color: Theme.subtext
        }
    }

    Menu {
        id: ctxMenu
        objectName: "ctxMenu"
        palette: ApplicationWindow.window.palette
        property string targetIdentify: ""
        MenuItem {
            objectName: "deleteMenuItem"
            text: qsTr("Delete original files…")
            onTriggered: {
                const info = Library.recordingFileInfo(ctxMenu.targetIdentify);
                // defer: opening a modal Dialog directly from a closing Menu's
                // triggered handler gets swallowed by the menu's popup grab
                Qt.callLater(function() {
                    confirmDlg.info = info;
                    confirmDlg.open();
                });
            }
        }
    }

    Dialog {
        id: confirmDlg
        objectName: "confirmDlg"
        palette: ApplicationWindow.window.palette
        property var info: ({})
        modal: true
        anchors.centerIn: parent
        width: 460
        title: qsTr("Delete original files")
        standardButtons: Dialog.Cancel
        closePolicy: Popup.CloseOnEscape

        function fmtSize(b) {
            if (b >= 1073741824) return (b / 1073741824).toFixed(2) + " GB";
            return (b / 1048576).toFixed(1) + " MB";
        }

        ColumnLayout {
            width: parent.width
            spacing: 12
            Label {
                Layout.fillWidth: true
                color: Theme.text
                wrapMode: Text.WordWrap
                text: confirmDlg.info.dateText
                      ? qsTr("Recording %1 · %2 segments · %3 files · %4")
                          .arg(confirmDlg.info.dateText)
                          .arg(confirmDlg.info.segmentCount)
                          .arg(confirmDlg.info.fileCount)
                          .arg(confirmDlg.fmtSize(confirmDlg.info.totalBytes || 0))
                      : ""
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: warnText.height + 16
                radius: Theme.radius
                color: Qt.rgba(Theme.danger.r, Theme.danger.g, Theme.danger.b, 0.12)
                border.color: Theme.danger
                Label {
                    id: warnText
                    anchors.left: parent.left; anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 10
                    color: Theme.danger
                    wrapMode: Text.WordWrap
                    text: qsTr("This permanently deletes the VID originals and LRV proxies of this recording from the card. This cannot be undone.")
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button { text: qsTr("Cancel"); onClicked: confirmDlg.close() }
                Button {
                    objectName: "deleteBtn"
                    text: qsTr("Delete permanently")
                    highlighted: true
                    palette.button: Theme.danger
                    palette.buttonText: "white"
                    onClicked: {
                        confirmDlg.close();
                        if (Exporter.busy) {
                            ApplicationWindow.window.notify(
                                qsTr("Export in progress — try again after it finishes"), true, false);
                            return;
                        }
                        Library.requestDeleteRecording(confirmDlg.info.identify);
                    }
                }
            }
        }
    }

    Connections {
        target: Library
        function onDeleteFinished(ok, removed, error) {
            list.currentIndex = -1;   // force the list to drop any stale selection
        }
    }
}