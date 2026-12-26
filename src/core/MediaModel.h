#pragma once
#include <QString>
#include <QDateTime>
#include <QList>
#include <QMetaType>
#include <QObject>

namespace core {

enum class FileKind { Vid, Lrv, Img, Other };

struct ProbeInfo {
    qint64 durationMs = 0;
    int width = 0, height = 0;
    double fps = 0;
    QString codec;
    bool valid = false;
};

struct IndexMeta {
    QString model, firmware;
    QDateTime creationTime;
    int totalTimeSec = 0;
    int width = 0, height = 0;
    int fps = 0;
    int groupType = -1, groupIndex = -1, groupTotal = 0;
    QString identify;
    bool valid = false;
};

struct MediaFile {
    QString path;
    FileKind kind = FileKind::Other;
    QDateTime stamp;      // timestamp parsed from filename
    int lensCode = -1;    // -1 = absent (Ace/GO naming)
    int seq = 0;
    qint64 size = 0;
    QDateTime mtime;
    ProbeInfo probe;
    IndexMeta idx;

    bool isVid() const { return kind == FileKind::Vid; }
    bool isLrv() const { return kind == FileKind::Lrv; }
    QString pairKey() const {
        return stamp.toString(QStringLiteral("yyyyMMdd_HHmmss"))
             + QLatin1Char('_') + QString::number(lensCode)
             + QLatin1Char('_') + QString::number(seq);
    }
};

struct Segment {
    MediaFile vid, lrv;   // empty path = missing
    qint64 durationMs = 0;
    qint64 startOffsetMs = 0;
    QString previewPath() const { return !lrv.path.isEmpty() ? lrv.path : vid.path; }
    bool hasVid() const { return !vid.path.isEmpty(); }
    bool hasLrv() const { return !lrv.path.isEmpty(); }
};

struct Recording {
    Q_GADGET
    Q_PROPERTY(QString identify MEMBER identify)
    Q_PROPERTY(QDateTime start MEMBER start)
    Q_PROPERTY(qint64 totalMs MEMBER totalMs)
    Q_PROPERTY(int sourceWidth MEMBER sourceWidth)
    Q_PROPERTY(int sourceHeight MEMBER sourceHeight)
    Q_PROPERTY(double sourceFps MEMBER sourceFps)
    Q_PROPERTY(QString model MEMBER model)
    Q_PROPERTY(bool complete MEMBER complete)
    Q_PROPERTY(bool exportable MEMBER exportable)
    Q_PROPERTY(int segmentCount READ segmentCount)
public:
    int segmentCount() const { return int(segments.size()); }
    QString identify;
    QDateTime start;
    QList<Segment> segments;
    qint64 totalMs = 0;
    int sourceWidth = 0, sourceHeight = 0;
    double sourceFps = 0;
    QString model;
    bool complete = true;
    bool exportable = true;   // false when VID missing
    QString thumbnailPath;
};

} // namespace core
Q_DECLARE_METATYPE(core::Recording)