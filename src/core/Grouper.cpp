#include "Grouper.h"
#include <QHash>
#include <algorithm>

namespace core {

static qint64 durationOf(const MediaFile &f) {
    if (f.idx.valid && f.idx.totalTimeSec > 0) return qint64(f.idx.totalTimeSec) * 1000;
    if (f.probe.valid && f.probe.durationMs > 0) return f.probe.durationMs;
    return 0;
}

static QDateTime startOf(const MediaFile &f) {
    if (f.idx.valid && f.idx.creationTime.isValid()) return f.idx.creationTime;
    return f.stamp;
}

static Recording buildRecording(const QList<MediaFile> &vids,
                                const QHash<QString, MediaFile> &lrvByKey) {
    Recording rec;
    QList<MediaFile> sorted = vids;
    std::sort(sorted.begin(), sorted.end(), [](const MediaFile &a, const MediaFile &b) {
        const int ia = a.idx.valid ? a.idx.groupIndex : -1;
        const int ib = b.idx.valid ? b.idx.groupIndex : -1;
        if (ia >= 0 && ib >= 0 && ia != ib) return ia < ib;
        if (a.seq != b.seq) return a.seq < b.seq;
        return startOf(a) < startOf(b);
    });
    qint64 offset = 0;
    for (const MediaFile &v : sorted) {
        Segment s;
        s.vid = v;
        const auto lrvIt = lrvByKey.constFind(v.pairKey());
        if (lrvIt != lrvByKey.constEnd()) s.lrv = *lrvIt;
        s.durationMs = durationOf(v);
        if (s.durationMs <= 0) s.durationMs = durationOf(s.lrv);
        s.startOffsetMs = offset;
        offset += s.durationMs;
        rec.segments.append(s);
    }
    rec.totalMs = offset;
    if (!sorted.isEmpty()) {
        const MediaFile &first = sorted.front();
        rec.start = startOf(first);
        rec.identify = first.idx.valid && !first.idx.identify.isEmpty()
                         ? first.idx.identify : first.path;
        rec.model = first.idx.model;
        rec.sourceWidth = first.idx.width;
        rec.sourceHeight = first.idx.height;
        rec.sourceFps = first.idx.fps;
        if (first.probe.valid) {
            if (rec.sourceWidth <= 0) { rec.sourceWidth = first.probe.width; rec.sourceHeight = first.probe.height; }
            if (rec.sourceFps <= 0) rec.sourceFps = first.probe.fps;
        }
        if (first.idx.valid && first.idx.groupTotal > 0
            && first.idx.groupTotal != sorted.size())
            rec.complete = false;
    }
    rec.exportable = std::all_of(rec.segments.begin(), rec.segments.end(),
                                 [](const Segment &s) { return s.hasVid(); });
    return rec;
}

QList<Recording> Grouper::group(const QList<MediaFile> &files,
                                const QHash<QString, IndexMeta> &index,
                                const GroupOptions &opt) {
    QList<MediaFile> enriched = files;
    QHash<QString, MediaFile> lrvByKey;
    for (MediaFile &f : enriched) {
        auto it = index.constFind(f.path);
        if (it != index.constEnd()) f.idx = *it;
        if (f.isLrv()) lrvByKey.insert(f.pairKey(), f);
    }

    QList<MediaFile> vids;
    for (const MediaFile &f : enriched)
        if (f.isVid()) vids.append(f);

    // ---- Rule 1 (authoritative): group by internal identify ----
    QHash<QString, QList<MediaFile>> byIdentify;
    QList<MediaFile> noIdentify;
    for (const MediaFile &v : vids) {
        if (v.idx.valid && !v.idx.identify.isEmpty())
            byIdentify[v.idx.identify].append(v);
        else
            noIdentify.append(v);
    }

    QList<Recording> out;
    for (auto it = byIdentify.constBegin(); it != byIdentify.constEnd(); ++it)
        out.append(buildRecording(it.value(), lrvByKey));

    // ---- Rules 2+3 (fallback): lens buckets, time-sorted, seq continuity / time gap ----
    // NOTE: bucket by lens code only — Ace/GO segments carry per-segment timestamps,
    // so bucketing by exact stamp would fragment every segment into its own group.
    QHash<QString, QList<MediaFile>> buckets;
    for (const MediaFile &v : noIdentify)
        buckets[QString::number(v.lensCode)].append(v);
    for (auto it = buckets.constBegin(); it != buckets.constEnd(); ++it) {
        QList<MediaFile> bucket = it.value();
        std::sort(bucket.begin(), bucket.end(), [](const MediaFile &a, const MediaFile &b) {
            if (a.stamp != b.stamp) return a.stamp < b.stamp;
            return a.seq < b.seq;
        });
        QList<MediaFile> run;
        QDateTime runEnd;
        auto flush = [&]() {
            if (!run.isEmpty()) { out.append(buildRecording(run, lrvByKey)); run.clear(); }
        };
        for (const MediaFile &v : bucket) {
            const QDateTime st = startOf(v);
            bool split = false;
            if (!run.isEmpty()) {
                if (v.seq != run.last().seq + 1) split = true;
                else if (runEnd.isValid() && st.isValid()) {
                    const qint64 gapSec = runEnd.secsTo(st);
                    if (gapSec > opt.gapThresholdSec) split = true;
                }
            }
            if (split) flush();
            run.append(v);
            runEnd = st.addMSecs(durationOf(v));
        }
        flush();
    }

    std::sort(out.begin(), out.end(),
              [](const Recording &a, const Recording &b) { return a.start > b.start; });
    return out;
}

} // namespace core