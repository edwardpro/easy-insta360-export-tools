// Headless playback verification against a real LRV file.
// Usage: tst_playback /path/to/LRV_xxx.lrv [rate]
#include "../src/playback/PlaybackController.h"
#include <QGuiApplication>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QTimer>
#include <QDebug>

int main(int argc, char *argv[]) {
    // AVFoundation (darwin backend) needs a real window-server connection;
    // offscreen platform cannot load media. Use cocoa (no window is shown).
    QGuiApplication app(argc, argv);
    QCoreApplication::addLibraryPath(QStringLiteral("/opt/homebrew/opt/qt/plugins"));
    QCoreApplication::addLibraryPath(QStringLiteral("/opt/homebrew/opt/qt/share/qt/plugins"));
    if (argc < 2) { qCritical("usage: tst_playback <file.lrv> [rate]"); return 2; }
    const double rate = argc > 2 ? QString(argv[2]).toDouble() : 1.0;

    QMediaPlayer player;
    QAudioOutput audio;
    player.setAudioOutput(&audio);
    player.setPlaybackRate(rate);
    player.setSource(playback::PlaybackController::playableUrl(QString::fromLocal8Bit(argv[1])));

    QObject::connect(&player, &QMediaPlayer::errorOccurred,
                     [](QMediaPlayer::Error e, const QString &s) {
        qCritical("PLAYER ERROR %d: %s", int(e), qPrintable(s));
        QCoreApplication::exit(1);
    });
    QObject::connect(&player, &QMediaPlayer::mediaStatusChanged,
                     [](QMediaPlayer::MediaStatus s) { qInfo("mediaStatus: %d", int(s)); });

    qint64 maxPos = 0;
    QTimer tick;
    QObject::connect(&tick, &QTimer::timeout, [&]() {
        maxPos = qMax(maxPos, player.position());
        qInfo("position=%lld duration=%lld state=%d", player.position(), player.duration(), int(player.playbackState()));
    });
    tick.start(500);

    QTimer::singleShot(4000, [&]() {
        qInfo("RESULT: maxPosition=%lld rate=%.1f", maxPos, rate);
        QCoreApplication::exit(maxPos > 0 ? 0 : 1);
    });
    player.play();
    return app.exec();
}