#include "PlaybackController.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QStandardPaths>

namespace playback {

QUrl PlaybackController::playableUrl(const QString &path) {
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("mp4") || suffix == QLatin1String("mov")
        || suffix == QLatin1String("m4v"))
        return QUrl::fromLocalFile(path);
#ifndef Q_OS_MACOS
    // Windows/Linux use the FFmpeg media backend which reads .lrv/.insv by content;
    // no symlink workaround (and Windows symlinks need privileges) is required.
    return QUrl::fromLocalFile(path);
#else
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                      + QStringLiteral("/xinsta-play");
    QDir().mkpath(dir);
    const QString key = QString::fromUtf8(QCryptographicHash::hash(
        path.toUtf8(), QCryptographicHash::Md5).toHex());
    const QString link = dir + QLatin1Char('/') + key + QStringLiteral(".mp4");
    if (QFile::exists(link)) {
        if (QFile::symLinkTarget(link) == path) return QUrl::fromLocalFile(link);
        QFile::remove(link);
    }
    QFile::link(path, link);
    return QUrl::fromLocalFile(link);
#endif
}

PlaybackController::PlaybackController(QObject *parent) : QObject(parent) {
    for (int i = 0; i < 2; ++i) {
        m_players[i].setAudioOutput(&m_audio[i]);
        connect(&m_players[i], &QMediaPlayer::mediaStatusChanged, this,
                [this, i](QMediaPlayer::MediaStatus st) {
            if (i != m_active) return;
            if (st == QMediaPlayer::EndOfMedia) {
                if (m_preloadedSeg == m_currentSeg + 1) swapToPreloaded();
                else if (m_currentSeg + 1 < segmentCount()) loadSegment(m_currentSeg + 1);
                else { m_playing = false; emit playingChanged(); emit endOfRecording(); }
            }
            if ((st == QMediaPlayer::LoadedMedia || st == QMediaPlayer::BufferedMedia)
                && m_pendingSeek >= 0) {
                m_players[m_active].setPosition(m_pendingSeek);
                m_pendingSeek = -1;
            }
        });
        connect(&m_players[i], &QMediaPlayer::errorOccurred, this,
                [this, i](QMediaPlayer::Error, const QString &msg) {
            if (i == m_active) qWarning("Playback error: %s", qPrintable(msg));
        });
    }
    connect(&m_tick, &QTimer::timeout, this, &PlaybackController::tick);
    m_tick.start(50);
}

QObject *PlaybackController::activePlayer() const {
    return const_cast<QMediaPlayer *>(&m_players[m_active]);
}

void PlaybackController::setVolume(double v) {
    m_volume = qBound(0.0, v, 1.0);
    applyAudioState();
    emit volumeChanged();
}

void PlaybackController::setMuteFast(bool mute) { m_muteFast = mute; applyAudioState(); }

void PlaybackController::applyAudioState() {
    const bool muted = m_muteFast && m_rate >= 4.0;
    for (int i = 0; i < 2; ++i) {
        m_audio[i].setMuted(muted);
        m_audio[i].setVolume(m_volume);
    }
}

void PlaybackController::stop() {
    setRecording(core::Recording{});
}

void PlaybackController::setVideoSink(QVideoSink *sink) {
    m_sink = sink;
    m_players[m_active].setVideoOutput(sink);
    m_players[1 - m_active].setVideoOutput(nullptr);
}

void PlaybackController::setRecording(const core::Recording &rec) {
    m_players[0].stop(); m_players[1].stop();
    m_timeline = core::VirtualTimeline(rec);
    m_currentSeg = -1; m_preloadedSeg = -1;
    m_positionMs = 0; m_inMs = -1; m_outMs = -1;
    m_playing = false;
    emit recordingChanged(); emit durationChanged(); emit marksChanged();
    emit positionChanged(); emit playingChanged();
    if (!rec.segments.isEmpty()) loadSegment(0);
}

void PlaybackController::loadSegment(int i, qint64 seekLocalMs, bool autoplay) {
    const auto &segs = m_timeline.recording().segments;
    if (i < 0 || i >= segs.size()) return;
    const QString path = segs[i].previewPath();
    if (path.isEmpty()) return;
    m_currentSeg = i;
    emit currentSegmentChanged();
    m_pendingSeek = seekLocalMs;
    auto &p = m_players[m_active];
    p.setVideoOutput(m_sink);
    p.setPlaybackRate(m_rate);
    p.setSource(playableUrl(path));
    if (seekLocalMs >= 0) {
        // setPosition needs loaded media; handled in mediaStatusChanged
    }
    if (autoplay) { m_playing = true; p.play(); emit playingChanged(); }
    m_preloadedSeg = -1;
}

void PlaybackController::preloadNext() {
    const int next = m_currentSeg + 1;
    const auto &segs = m_timeline.recording().segments;
    if (next >= segs.size() || m_preloadedSeg == next) return;
    const QString path = segs[next].previewPath();
    if (path.isEmpty()) return;
    auto &p = m_players[1 - m_active];
    p.setPlaybackRate(m_rate);
    p.setSource(playableUrl(path));
    p.pause();
    m_preloadedSeg = next;
}

void PlaybackController::swapToPreloaded() {
    if (m_swapping) return;
    m_swapping = true;
    m_players[m_active].stop();
    m_players[m_active].setVideoOutput(nullptr);
    m_active = 1 - m_active;
    m_currentSeg = m_preloadedSeg;
    m_preloadedSeg = -1;
    m_players[m_active].setVideoOutput(m_sink);
    m_players[m_active].play();
    emit activePlayerChanged();
    emit currentSegmentChanged();
    m_swapping = false;
}

void PlaybackController::tick() {
    if (m_currentSeg < 0) return;
    const auto &segs = m_timeline.recording().segments;
    if (m_currentSeg >= segs.size()) return;
    auto &p = m_players[m_active];
    const qint64 local = p.position();
    const qint64 global = m_timeline.globalOf(m_currentSeg, local);
    if (global != m_positionMs) { m_positionMs = global; emit positionChanged(); }

    if (m_playing) {
        const qint64 segDur = segs[m_currentSeg].durationMs > 0
                            ? segs[m_currentSeg].durationMs : p.duration();
        const qint64 remaining = segDur - local;
        // preload ~1.5s of REAL time before the boundary, whatever the rate
        if (remaining > 0 && remaining < qint64(1500 * m_rate)) preloadNext();
        // fallback swap when next is preloaded and boundary is imminent
        if (m_preloadedSeg == m_currentSeg + 1 && segDur > 0 && remaining <= qint64(60 * m_rate))
            swapToPreloaded();
    }
}

void PlaybackController::play() {
    if (m_currentSeg < 0) return;
    m_playing = true;
    m_players[m_active].play();
    emit playingChanged();
}

void PlaybackController::pause() {
    m_playing = false;
    m_players[m_active].pause();
    emit playingChanged();
}

void PlaybackController::toggle() { m_playing ? pause() : play(); }

void PlaybackController::seek(qint64 globalMs) {
    const auto loc = m_timeline.locate(globalMs);
    if (loc.segment < 0) return;
    m_positionMs = globalMs;
    emit positionChanged();
    if (loc.segment == m_currentSeg) {
        auto &p = m_players[m_active];
        if (p.mediaStatus() >= QMediaPlayer::LoadedMedia)
            p.setPosition(loc.localMs);
        else
            m_pendingSeek = loc.localMs;   // applied when media finishes loading
    } else {
        loadSegment(loc.segment, loc.localMs, m_playing);
    }
}

void PlaybackController::setRate(double r) {
    if (r <= 0 || qFuzzyCompare(r, m_rate)) return;
    m_rate = r;
    for (auto &p : m_players) p.setPlaybackRate(r);
    applyAudioState();
    emit rateChanged();
}

void PlaybackController::markIn() {
    m_inMs = m_positionMs;
    if (m_outMs >= 0 && m_outMs <= m_inMs) m_outMs = -1;
    emit marksChanged();
}

void PlaybackController::markOut() {
    m_outMs = m_positionMs;
    if (m_inMs >= 0 && m_outMs <= m_inMs) m_inMs = -1;
    emit marksChanged();
}

void PlaybackController::setIn(qint64 ms) {
    m_inMs = qBound<qint64>(0, ms, m_timeline.totalMs());
    if (m_outMs >= 0 && m_outMs <= m_inMs) m_outMs = -1;
    emit marksChanged();
}

void PlaybackController::setOut(qint64 ms) {
    m_outMs = qBound<qint64>(0, ms, m_timeline.totalMs());
    if (m_inMs >= 0 && m_outMs <= m_inMs) m_inMs = -1;
    emit marksChanged();
}

void PlaybackController::clearMarks() { m_inMs = m_outMs = -1; emit marksChanged(); }

QVariantList PlaybackController::segmentBoundaries() const {
    QVariantList out;
    for (const auto &s : m_timeline.recording().segments)
        out.append(s.startOffsetMs);
    return out;
}

} // namespace playback