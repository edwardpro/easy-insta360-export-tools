import QtQuick
import QtQuick.Controls

// Global virtual timeline: segment ticks, IN/OUT region, playhead, click/drag seek.
Item {
    id: bar
    readonly property real dur: Math.max(1, Playback.durationMs)
    readonly property var bounds: Playback.segmentBoundaries()

    function xToMs(x) { return Math.max(0, Math.min(1, x / width)) * dur; }
    function msToX(ms) { return ms / dur * width; }

    Rectangle {
        id: track
        anchors.left: parent.left; anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        height: 14; radius: 7
        color: Theme.dark ? "#2c3038" : "#e2e4e8"

        // selection region
        Rectangle {
            visible: Playback.inMs >= 0 || Playback.outMs >= 0
            x: msToX(Playback.inMs >= 0 ? Playback.inMs : 0)
            width: Math.max(0, msToX(Playback.outMs >= 0 ? Playback.outMs : dur) - x)
            height: parent.height; radius: 7
            color: Theme.mark; opacity: 0.35
        }
        // played region
        Rectangle {
            x: 0; width: msToX(Playback.positionMs)
            height: parent.height; radius: 7
            color: Theme.accent; opacity: 0.55
        }
        // segment boundary ticks
        Repeater {
            model: bar.bounds
            Rectangle {
                required property var modelData
                x: msToX(modelData) - 1
                width: 2; height: track.height + 6; y: -3
                color: Theme.subtext; opacity: 0.7
            }
        }
    }

    // playhead
    Rectangle {
        x: msToX(Playback.positionMs) - 6
        anchors.verticalCenter: parent.verticalCenter
        width: 12; height: 22; radius: 6
        color: Theme.accent
        border.color: "white"; border.width: 1
    }

    // IN / OUT handles (draggable)
    Repeater {
        model: [ { ms: Playback.inMs, label: "I" }, { ms: Playback.outMs, label: "O" } ]
        Rectangle {
            required property var modelData
            visible: modelData.ms >= 0
            x: msToX(Math.max(0, modelData.ms)) - 7
            anchors.verticalCenter: parent.verticalCenter
            width: 14; height: 28; radius: 4
            color: Theme.mark
            Label {
                anchors.centerIn: parent
                text: modelData.label; color: "white"; font.pixelSize: 11; font.bold: true
            }
            MouseArea {
                anchors.fill: parent
                anchors.margins: -6
                preventStealing: true
                onPositionChanged: {
                    if (!pressed) return;
                    const p = mapToItem(bar, mouse.x, mouse.y);
                    const ms = xToMs(p.x);
                    if (modelData.label === "I") Playback.setIn(ms);
                    else Playback.setOut(ms);
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: Playback.loaded
        onPressed: Playback.seek(xToMs(mouse.x))
        onPositionChanged: if (pressed) Playback.seek(xToMs(mouse.x))
    }
}