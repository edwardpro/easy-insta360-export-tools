// Headless delete-feature test on synthetic files (never touches real cards).
#include "../src/core/LibraryController.h"
#include "../src/core/AppSettings.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QDebug>

static void touch(const QString &path, qint64 size) {
    QFile f(path);
    f.open(QIODevice::WriteOnly);
    f.resize(size);
    f.close();
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("xInstaEasyExport-test"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_delete"));

    // Real-data mode: tst_delete <dir-with-DCIM>  (copies of real card files)
    if (argc > 1) {
        const QString root = QString::fromLocal8Bit(argv[1]);
        core::AppSettings settings;
        core::LibraryController lib(&settings);
        lib.openFolder(root);
        qInfo("recordings: %d", lib.model()->rowCount());
        const auto recs = lib.model()->recordings();
        if (recs.isEmpty()) { qCritical("no recordings"); return 1; }
        const QString target = recs.first().identify;
        qInfo("target identify: %s", qPrintable(target));
        const auto info = lib.recordingFileInfo(target);
        qInfo("info: files=%d bytes=%lld segments=%d",
              info.value("fileCount").toInt(), info.value("totalBytes").toLongLong(),
              info.value("segmentCount").toInt());
        const bool ok = lib.deleteRecordingFiles(target);
        qInfo("delete ok=%d, recordings after=%d", ok, lib.model()->rowCount());
        return ok ? 0 : 1;
    }

    QTemporaryDir tmp;
    const QString cam = tmp.path() + QStringLiteral("/DCIM/Camera02");
    QDir().mkpath(cam);
    // recording A: 2 segments; recording B: 1 segment (must survive)
    touch(cam + "/VID_20210301_100000_001.mp4", 1000);
    touch(cam + "/LRV_20210301_100000_001.lrv", 100);
    touch(cam + "/VID_20210301_100100_002.mp4", 1000);
    touch(cam + "/LRV_20210301_100100_002.lrv", 100);
    touch(cam + "/VID_20210301_110000_003.mp4", 1000);
    touch(cam + "/LRV_20210301_110000_003.lrv", 100);

    core::AppSettings settings;
    core::LibraryController lib(&settings);
    lib.openFolder(tmp.path());
    if (lib.model()->rowCount() != 2) {
        qCritical("expected 2 recordings, got %d", lib.model()->rowCount());
        return 1;
    }
    const QString idA = lib.model()->get(1).identify;   // older recording first? sorted desc by start
    const auto recs = lib.model()->recordings();
    QString target;
    for (const auto &r : recs)
        if (r.segments.size() == 2) target = r.identify;
    if (target.isEmpty()) { qCritical("2-segment recording not found"); return 1; }

    const auto info = lib.recordingFileInfo(target);
    if (info.value("fileCount").toInt() != 4) {
        qCritical("expected 4 files, got %d", info.value("fileCount").toInt());
        return 1;
    }
    bool ok = lib.deleteRecordingFiles(target);
    if (!ok) { qCritical("delete failed"); return 1; }
    if (QFile::exists(cam + "/VID_20210301_100000_001.mp4")
        || QFile::exists(cam + "/LRV_20210301_100100_002.lrv")) {
        qCritical("target files still exist"); return 1;
    }
    if (!QFile::exists(cam + "/VID_20210301_110000_003.mp4")
        || !QFile::exists(cam + "/LRV_20210301_110000_003.lrv")) {
        qCritical("unrelated recording was damaged"); return 1;
    }
    if (lib.model()->rowCount() != 1) {
        qCritical("model not refreshed, rows=%d", lib.model()->rowCount()); return 1;
    }
    qInfo("DELETE TEST PASS: 4 files removed, other recording intact, model refreshed");
    return 0;
}