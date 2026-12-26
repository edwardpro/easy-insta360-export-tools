#pragma once
#include "../core/MediaModel.h"
#include "../core/VirtualTimeline.h"
#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoSink>
#include <QTimer>

namespace playback {

// Gapless-ish preview: two QMediaPlayers, preload next segment, swap at boundary.
class PlaybackController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* activePlayer READ activePlayer NOTIFY activePlayerChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(qint64 positionMs READ positionMs NOTIFY positionChanged)
    Q_PROPERTY(qint64 durationMs READ durationMs NOTIFY durationChanged)
    Q_PROPERTY(double rate READ rate WRITE setRate NOTIFY rateChanged)
    Q_PROPERTY(qint64 inMs READ inMs NOTIFY marksChanged)
    Q_PROPERTY(qint64 outMs READ outMs NOTIFY marksChanged)
    Q_PROPERTY(bool hasMarks READ hasMarks NOTIFY marksChanged)
    Q_PROPERTY(int segmentCount READ segmentCount NOTIFY recordingChanged)
    Q_PROPERTY(int currentSegment READ currentSegment NOTIFY currentSegmentChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY recordingChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
public:
    explicit PlaybackController(QObject *parent = nullptr);

    QObject *activePlayer() const;
    bool playing() const { return m_playing; }
    qint64 positionMs() const { return m_positionMs; }
    qint64 durationMs() const { return m_timeline.totalMs(); }
    double rate() const { return m_rate; }
    qint64 inMs() const { return m_inMs; }
    qint64 outMs() const { return m_outMs; }
    bool hasMarks() const { return m_inMs >= 0 && m_outMs > m_inMs; }
    int segmentCount() const { return int(m_timeline.recording().segments.size()); }
    int currentSegment() const { return m_currentSeg; }
    bool loaded() const { return !m_timeline.recording().segments.isEmpty(); }
    double volume() const { return m_volume; }
    void setVolume(double v);

    Q_INVOKABLE void setRecording(const core::Recording &rec);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void setVideoSink(QVideoSink *sink);

    // AVFoundation (macOS darwin backend) rejects unknown extensions (.lrv/.insv);
    // expose the same file through a .mp4-named symlink (zero copy).
    static QUrl playableUrl(const QString &path);
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void seek(qint64 globalMs);
    Q_INVOKABLE void setRate(double r);
    Q_INVOKABLE void markIn();
    Q_INVOKABLE void markOut();
    Q_INVOKABLE void setIn(qint64 ms);
    Q_INVOKABLE void setOut(qint64 ms);
    Q_INVOKABLE void clearMarks();
    Q_INVOKABLE QVariantList segmentBoundaries() const;
    Q_INVOKABLE void setMuteFast(bool mute);

    Q_INVOKABLE core::Recording recording() const { return m_timeline.recording(); }

signals:
    void activePlayerChanged();
    void playingChanged();
    void positionChanged();
    void durationChanged();
    void rateChanged();
    void marksChanged();
    void recordingChanged();
    void currentSegmentChanged();
    void volumeChanged();
    void endOfRecording();

private:
    void loadSegment(int i, qint64 seekLocalMs = -1, bool autoplay = true);
    void preloadNext();
    void swapToPreloaded();
    void tick();
    void applyAudioState();

    QMediaPlayer m_players[2];
    QAudioOutput m_audio[2];
    int m_active = 0;
    int m_preloadedSeg = -1;      // segment loaded into the inactive player
    int m_currentSeg = -1;
    bool m_playing = false;
    bool m_swapping = false;
    qint64 m_positionMs = 0;
    qint64 m_pendingSeek = -1;
    double m_rate = 1.0;
    double m_volume = 1.0;
    bool m_muteFast = true;
    qint64 m_inMs = -1, m_outMs = -1;
    core::VirtualTimeline m_timeline;
    QTimer m_tick;
    QVideoSink *m_sink = nullptr;
};

} // namespace playback