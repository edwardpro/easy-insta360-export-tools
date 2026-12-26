// Headless export verification against real card media.
// Usage: tst_export <VID_seg1> <VID_seg2> <outdir>
#include "../src/export/ExportEngine.h"
#include "../src/core/MediaModel.h"
#include "../src/core/ProbeService.h"
#include <QCoreApplication>
#include <QTimer>
#include <QDir>
#include <QDebug>

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    if (argc < 4) { qCritical("usage: tst_export <vid1> <vid2> <outdir>"); return 2; }

    core::Recording rec;
    for (int i = 0; i < 2; ++i) {
        core::Segment s;
        s.vid.path = QString::fromLocal8Bit(argv[i + 1]);
        s.durationMs = 60000;
        s.startOffsetMs = i * 60000;
        rec.segments.append(s);
    }
    rec.totalMs = 120000;
    rec.exportable = true;
    const auto probe = core::ProbeService::probeSync(rec.segments[0].vid.path);
    rec.sourceWidth = probe.width; rec.sourceHeight = probe.height; rec.sourceFps = probe.fps;
    qInfo("source: %dx%d @%.1ffps", probe.width, probe.height, probe.fps);

    const QString outDir = QString::fromLocal8Bit(argv[3]);
    QDir().mkpath(outDir);

    exportengine::ExportEngine engine;
    int stage = 0;
    QObject::connect(&engine, &exportengine::ExportEngine::finished,
                     [&](bool ok, const QString &path, const QString &err) {
        qInfo("EXPORT %s: ok=%d path=%s err=%s", stage == 0 ? "copy" : "720p", ok,
              qPrintable(path), qPrintable(err));
        if (!ok) QCoreApplication::exit(1);
        if (stage == 0) {
            stage = 1;
            engine.startExport(rec, 5000, 75000, outDir,
                               QStringLiteral("test_720p.mp4"), 720);
        } else {
            QCoreApplication::exit(0);
        }
    });
    QObject::connect(&engine, &exportengine::ExportEngine::progressChanged, [&]() {
        static int last = -1;
        const int p = int(engine.progress() * 100);
        if (p / 10 != last / 10) { last = p; qInfo("progress %d%%", p); }
    });

    // selection 5s..75s crosses the segment boundary at 60s
    engine.startExport(rec, 5000, 75000, outDir, QStringLiteral("test_copy.mp4"), 0);
    QTimer::singleShot(180000, []() { qCritical("TIMEOUT"); QCoreApplication::exit(1); });
    return app.exec();
}