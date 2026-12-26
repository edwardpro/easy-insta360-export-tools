#include <QtTest>
#include <QRegularExpression>
#include "core/Scanner.h"
#include "core/CardIndexReader.h"
#include "core/Grouper.h"
#include "core/VirtualTimeline.h"
#include "export/ExportEngine.h"

using namespace core;

// ---- tiny protobuf writer for synthetic fixtures ----
static void wVarint(QByteArray &b, quint64 v) {
    while (v >= 0x80) { b.append(char((v & 0x7f) | 0x80)); v >>= 7; }
    b.append(char(v));
}
static void wKey(QByteArray &b, int field, int wire) { wVarint(b, (quint64(field) << 3) | wire); }
static void wBytes(QByteArray &b, int field, const QByteArray &v) {
    wKey(b, field, 2); wVarint(b, v.size()); b.append(v);
}
static void wNum(QByteArray &b, int field, quint64 v) { wKey(b, field, 0); wVarint(b, v); }

static QByteArray makeEntry(const QString &path, const QString &identify, int index,
                            int totalSec, quint64 creation) {
    QByteArray group;
    wNum(group, 1, 12);            // type = VideoLooprecording
    wNum(group, 2, index);
    wBytes(group, 3, identify.toUtf8());
    wNum(group, 4, 0);             // total = 0 (loop)
    QByteArray meta;
    wBytes(meta, 2, "Insta360 Ace");
    wNum(meta, 7, creation);
    wNum(meta, 10, totalSec);
    wBytes(meta, 26, group);
    QByteArray entry;
    wBytes(entry, 1, path.toUtf8());
    wBytes(entry, 2, meta);
    QByteArray out;
    wBytes(out, 1, entry);
    return out;
}

static MediaFile mk(const QString &name, const QString &dir = QStringLiteral("/card/DCIM/Camera02")) {
    MediaFile f;
    if (!Scanner::parseFileName(name, f)) f.kind = FileKind::Other;
    f.path = dir + QLatin1Char('/') + name;
    return f;
}

class TestCore : public QObject {
    Q_OBJECT
private slots:
    void fileNameParsing() {
        MediaFile f;
        QVERIFY(Scanner::parseFileName(QStringLiteral("VID_20210223_235142_001.mp4"), f));
        QCOMPARE(f.kind, FileKind::Vid);
        QCOMPARE(f.lensCode, -1);
        QCOMPARE(f.seq, 1);
        QCOMPARE(f.stamp, QDateTime::fromString("20210223235142", "yyyyMMddHHmmss"));
        QVERIFY(Scanner::parseFileName(QStringLiteral("LRV_20210223_235142_001.lrv"), f));
        QCOMPARE(f.kind, FileKind::Lrv);
        QVERIFY(Scanner::parseFileName(QStringLiteral("VID_20231218_150323_10_022.insv"), f));
        QCOMPARE(f.lensCode, 10);
        QCOMPARE(f.seq, 22);
        QVERIFY(!Scanner::parseFileName(QStringLiteral("GX010007.MP4"), f));
        QVERIFY(!Scanner::parseFileName(QStringLiteral("random.mp4"), f));
    }

    void cardIndexParse() {
        QByteArray data;
        data.append(makeEntry("/DCIM/Camera02/VID_20210223_235142_001.mp4",
                              "/DCIM/Camera02/VID_20210223_235142_001.mp4", 0, 60, 20210223235142ULL));
        data.append(makeEntry("/DCIM/Camera02/VID_20210223_235243_002.mp4",
                              "/DCIM/Camera02/VID_20210223_235142_001.mp4", 2, 60, 20210223235243ULL));
        const auto idx = CardIndexReader::parse(data, QStringLiteral("/card"));
        QCOMPARE(idx.size(), 2);
        const auto m = idx.value("/card/DCIM/Camera02/VID_20210223_235243_002.mp4");
        QVERIFY(m.valid);
        QCOMPARE(m.model, QString("Insta360 Ace"));
        QCOMPARE(m.totalTimeSec, 60);
        QCOMPARE(m.groupIndex, 2);
        QCOMPARE(m.groupType, 12);
        QCOMPARE(m.creationTime, QDateTime::fromString("20210223235243", "yyyyMMddHHmmss"));
        QCOMPARE(m.identify, QString("/DCIM/Camera02/VID_20210223_235142_001.mp4"));
    }

    void groupByIdentify() {
        // two recordings; second restarts only 52s after first ends (real-card case)
        QList<MediaFile> files;
        QHash<QString, IndexMeta> index;
        const QString idA = "/DCIM/Camera02/VID_20210301_144847_675.mp4";
        const QString idB = "/DCIM/Camera02/VID_20210301_144944_676.mp4";
        files << mk("VID_20210301_144847_675.mp4") << mk("LRV_20210301_144847_675.lrv")
              << mk("VID_20210301_144944_676.mp4") << mk("LRV_20210301_144944_676.lrv");
        for (const MediaFile &f : files) {
            if (!f.isVid()) continue;
            IndexMeta m; m.valid = true; m.model = "Insta360 Ace"; m.totalTimeSec = 60;
            m.identify = f.seq == 675 ? idA : idB;
            m.groupIndex = f.seq == 675 ? 0 : 0;
            m.creationTime = f.stamp;
            index.insert(f.path, m);
        }
        const auto recs = Grouper::group(files, index);
        QCOMPARE(recs.size(), 2);   // identify wins; 180s gap rule would merge these
        for (const auto &r : recs) {
            QCOMPARE(r.segments.size(), 1);
            QVERIFY(r.segments[0].hasLrv());
            QCOMPARE(r.totalMs, 60000);
        }
    }

    void groupFallbackGap() {
        // no index: seq continuous, per-segment stamps; first clip is a 5s tail,
        // second starts 57s later => 52s real gap (the real-card restart case)
        QList<MediaFile> files;
        files << mk("VID_20210301_144847_675.mp4") << mk("VID_20210301_144944_676.mp4");
        files[0].probe.valid = true; files[0].probe.durationMs = 5000;
        files[1].probe.valid = true; files[1].probe.durationMs = 60000;
        GroupOptions opt; opt.gapThresholdSec = 180;
        QCOMPARE(Grouper::group(files, {}, opt).size(), 1);  // known limitation, documented
        opt.gapThresholdSec = 10;
        QCOMPARE(Grouper::group(files, {}, opt).size(), 2);
        // seq discontinuity splits regardless of gap
        QList<MediaFile> jump;
        jump << mk("VID_20210301_144847_675.mp4") << mk("VID_20210301_144948_679.mp4");
        for (MediaFile &f : jump) { f.probe.valid = true; f.probe.durationMs = 60000; }
        QCOMPARE(Grouper::group(jump, {}, GroupOptions{}).size(), 2);
    }

    void timelineMapping() {
        Recording r;
        for (int i = 0; i < 3; ++i) {
            Segment s; s.durationMs = 60000; s.startOffsetMs = i * 60000;
            s.vid.path = QString("v%1").arg(i);
            r.segments.append(s);
        }
        r.totalMs = 180000;
        VirtualTimeline tl(r);
        auto loc = tl.locate(65000);
        QCOMPARE(loc.segment, 1);
        QCOMPARE(loc.localMs, 5000);
        QCOMPARE(tl.globalOf(2, 1000), 121000);
        QCOMPARE(tl.locate(999999).segment, 2);
        QCOMPARE(tl.locate(-5).localMs, 0);
    }

    void resolutionLadder() {
        const auto l4k = exportengine::ExportEngine::resolutionOptions(2160);
        QCOMPARE(l4k.size(), 5);   // source + 2K + 1080 + 720 + 540
        const auto l1080 = exportengine::ExportEngine::resolutionOptions(1080);
        QCOMPARE(l1080.size(), 3); // source + 720 + 540
        const auto l720 = exportengine::ExportEngine::resolutionOptions(720);
        QCOMPARE(l720.size(), 2);
        QCOMPARE(l1080[0].toMap().value("height").toInt(), 0); // source = copy mode
    }

    void fileNameSuggestion() {
        const QString n = exportengine::ExportEngine::suggestFileName("20210223", 125400);
        QVERIFY(QRegularExpression("^20210223_\\d{8}-\\d{6}_125s\\.mp4$").match(n).hasMatch());
    }

    void realCardRegression() {
        const QString card = qEnvironmentVariable("INSTA_CARD");
        if (card.isEmpty()) QSKIP("Set INSTA_CARD=/Volumes/... to run the real-card regression");
        const auto files = Scanner::scanDir(card);
        QVERIFY(files.size() > 0);
        const auto index = CardIndexReader::read(card);
        const auto recs = Grouper::group(files, index);
        QVERIFY(recs.size() > 0);
        int paired = 0, total = 0;
        for (const auto &r : recs)
            for (const auto &s : r.segments) { ++total; if (s.hasLrv() && s.hasVid()) ++paired; }
        qInfo("real card: %lld files, %lld groups, %d/%d segments paired",
              files.size(), recs.size(), paired, total);
        QCOMPARE(paired, total);   // every VID has its LRV on this card
        // every group's segments must be time-contiguous in offset
        for (const auto &r : recs) {
            qint64 off = 0;
            for (const auto &s : r.segments) { QCOMPARE(s.startOffsetMs, off); off += s.durationMs; }
            QCOMPARE(r.totalMs, off);
        }
    }
};

QTEST_MAIN(TestCore)
#include "tst_core.moc"