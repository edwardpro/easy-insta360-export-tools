import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Drawer {
    id: drawer
    objectName: "taskDrawer"
    edge: Qt.RightEdge
    width: Math.min(420, ApplicationWindow.window.width * 0.9)
    height: ApplicationWindow.window.height
    modal: false
    dim: false
    palette: ApplicationWindow.window.palette

    Rectangle {
        anchors.fill: parent
        color: Theme.panel
        border.color: Theme.border

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.pad
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: qsTr("Tasks")
                    color: Theme.text; font.pixelSize: 16; font.bold: true
                }
                Label {
                    text: qsTr("(%1 active)").arg(Tasks.activeCount)
                    color: Theme.subtext; font.pixelSize: 12
                    visible: Tasks.activeCount > 0
                }
                Item { Layout.fillWidth: true }
                Button { text: "✕"; flat: true; onClicked: drawer.close() }
            }

            ListView {
                id: taskList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 8
                model: Tasks
                ScrollBar.vertical: ScrollBar {}

                delegate: Rectangle {
                    id: taskCard
                    required property int taskId
                    required property string taskType
                    required property string title
                    required property int status
                    required property string statusText
                    required property real progress
                    required property string detail
                    required property string timeText
                    required property bool cancellable
                    width: ListView.view.width
                    height: cardCol.height + Theme.pad * 2
                    radius: Theme.radius
                    color: Theme.card
                    border.color: status === 3 ? Theme.danger : Theme.border

                    ColumnLayout {
                        id: cardCol
                        anchors.left: parent.left; anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: Theme.pad
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Label {
                                text: taskCard.taskType === "export" ? "⬆" : "🗑"
                                font.pixelSize: 14
                            }
                            Label {
                                text: taskCard.title
                                color: Theme.text; font.pixelSize: 13
                                elide: Text.ElideMiddle
                                Layout.fillWidth: true
                            }
                            Rectangle {
                                radius: 4
                                color: taskCard.status === 2 ? Qt.rgba(0.2, 0.7, 0.4, 0.18)
                                     : taskCard.status === 3 ? Qt.rgba(Theme.danger.r, Theme.danger.g, Theme.danger.b, 0.15)
                                     : taskCard.status === 1 ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.15)
                                     : Qt.rgba(Theme.subtext.r, Theme.subtext.g, Theme.subtext.b, 0.12)
                                implicitWidth: statusLabel.width + 12
                                implicitHeight: statusLabel.height + 4
                                Label {
                                    id: statusLabel
                                    anchors.centerIn: parent
                                    text: taskCard.statusText
                                    font.pixelSize: 11
                                    color: taskCard.status === 2 ? "#34c07c"
                                         : taskCard.status === 3 ? Theme.danger
                                         : taskCard.status === 1 ? Theme.accent : Theme.subtext
                                }
                            }
                        }

                        ProgressBar {
                            Layout.fillWidth: true
                            visible: taskCard.status === 1 || taskCard.status === 0
                            value: taskCard.progress
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: taskCard.detail
                                color: taskCard.status === 3 ? Theme.danger : Theme.subtext
                                font.pixelSize: 11
                                elide: Text.ElideMiddle
                                Layout.fillWidth: true
                            }
                            Label { text: taskCard.timeText; color: Theme.subtext; font.pixelSize: 11 }
                            Button {
                                visible: taskCard.cancellable
                                text: qsTr("Cancel")
                                flat: true
                                font.pixelSize: 11
                                onClicked: Tasks.cancelTask(taskCard.taskId)
                            }
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: Tasks.count === 0
                    text: qsTr("No tasks yet")
                    color: Theme.subtext
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Task history is kept for this session only.")
                color: Theme.subtext; font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }
    }
}