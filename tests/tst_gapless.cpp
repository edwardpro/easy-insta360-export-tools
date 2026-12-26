// Verifies cross-segment continuous playback (dual-player preload swap).
// Usage: tst_gapless <LRV_seg1> <LRV_seg2>
#include "../src/playback/PlaybackController.h"
#include "../src/core/MediaModel.h"
#include <QGuiApplication>
#include <QVideoSink>
#include <QTimer>
#include <QDebug>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::addLibraryPath(QStringLiteral("/opt/homebrew/opt/qt/plugins"));
    if (argc < 3) { qCritical("usage: tst_gapless <seg1.lrv> <seg2.lrv>"); return 2; }

    core::Recording rec;
    for (int i = 0; i < 2; ++i) {
        core::Segment s;
        s.lrv.path = QString::fromLocal8Bit(argv[i + 1]);
        s.durationMs = 60000;
        s.startOffsetMs = i * 60000;
        rec.segments.append(s);
    }
    rec.totalMs = 120000;

    playback::PlaybackController ctl;
    QVideoSink sink;
    ctl.setVideoSink(&sink);
    ctl.setRecording(rec);
    const double rate = argc > 3 ? QString::fromLocal8Bit(argv[3]).toDouble() : 8.0;
    ctl.setRate(rate);
    ctl.seek(57000);          // 3s before boundary, crosses quickly at high rate
    ctl.play();

    QTimer::singleShot(4000, [&]() {
        const qint64 pos = ctl.positionMs();
        const int seg = ctl.currentSegment();
        qInfo("RESULT: position=%lld segment=%d rate=%.0f (expect position>60000, segment=1)", pos, seg, rate);
        QCoreApplication::exit(pos > 60000 && seg == 1 ? 0 : 1);
    });
    return app.exec();
}