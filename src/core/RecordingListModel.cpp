#include "RecordingListModel.h"

namespace core {

RecordingListModel::RecordingListModel(QObject *parent) : QAbstractListModel(parent) {}

int RecordingListModel::rowCount(const QModelIndex &) const { return int(m_recs.size()); }

QString RecordingListModel::formatDuration(qint64 ms) {
    const qint64 s = ms / 1000;
    return QStringLiteral("%1:%2:%3")
        .arg(s / 3600, 2, 10, QLatin1Char('0'))
        .arg((s % 3600) / 60, 2, 10, QLatin1Char('0'))
        .arg(s % 60, 2, 10, QLatin1Char('0'));
}

QVariant RecordingListModel::data(const QModelIndex &index, int role) const {
    if (index.row() < 0 || index.row() >= m_recs.size()) return {};
    const Recording &r = m_recs[index.row()];
    switch (role) {
    case IdentifyRole: return r.identify;
    case DurationTextRole: return formatDuration(r.totalMs);
    case DateTextRole: return r.start.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
    case SegmentCountRole: return int(r.segments.size());
    case ThumbnailRole: return r.thumbnailPath;
    case WidthRole: return r.sourceWidth;
    case HeightRole: return r.sourceHeight;
    case FpsRole: return r.sourceFps;
    case ModelRole: return r.model;
    case CompleteRole: return r.complete;
    case ExportableRole: return r.exportable;
    case TotalMsRole: return r.totalMs;
    case MissingLrvRole:
        for (const Segment &s : r.segments) if (!s.hasLrv()) return true;
        return false;
    }
    return {};
}

QHash<int, QByteArray> RecordingListModel::roleNames() const {
    return {
        { IdentifyRole, "identify" }, { DurationTextRole, "durationText" },
        { DateTextRole, "dateText" }, { SegmentCountRole, "segmentCount" },
        { ThumbnailRole, "thumbnail" }, { WidthRole, "sourceWidth" },
        { HeightRole, "sourceHeight" }, { FpsRole, "sourceFps" },
        { ModelRole, "cameraModel" }, { CompleteRole, "complete" },
        { ExportableRole, "exportable" }, { TotalMsRole, "totalMs" },
        { MissingLrvRole, "missingLrv" },
    };
}

void RecordingListModel::setRecordings(const QList<Recording> &recs) {
    beginResetModel();
    m_recs = recs;
    endResetModel();
    emit countChanged();
}

Recording RecordingListModel::get(int i) const {
    return (i >= 0 && i < m_recs.size()) ? m_recs[i] : Recording{};
}

QVariantMap RecordingListModel::getMap(int i) const {
    if (i < 0 || i >= m_recs.size()) return {};
    const Recording &r = m_recs[i];
    return {
        { QStringLiteral("identify"), r.identify },
        { QStringLiteral("durationText"), formatDuration(r.totalMs) },
        { QStringLiteral("totalMs"), r.totalMs },
        { QStringLiteral("sourceWidth"), r.sourceWidth },
        { QStringLiteral("sourceHeight"), r.sourceHeight },
        { QStringLiteral("sourceFps"), r.sourceFps },
        { QStringLiteral("segmentCount"), int(r.segments.size()) },
        { QStringLiteral("exportable"), r.exportable },
    };
}

void RecordingListModel::updateThumbnail(const QString &identify, const QString &path) {
    for (int i = 0; i < m_recs.size(); ++i) {
        if (m_recs[i].identify == identify) {
            m_recs[i].thumbnailPath = path;
            const QModelIndex ix = index(i);
            emit dataChanged(ix, ix, { ThumbnailRole });
            return;
        }
    }
}

void RecordingListModel::updateProbe(const QString &path, const ProbeInfo &info) {
    if (!info.valid) return;
    for (int i = 0; i < m_recs.size(); ++i) {
        Recording &r = m_recs[i];
        bool touched = false;
        for (Segment &s : r.segments) {
            if (s.vid.path == path && s.durationMs <= 0) {
                s.durationMs = info.durationMs; touched = true;
            }
            if (s.vid.path == path && r.sourceHeight <= 0) {
                r.sourceWidth = info.width; r.sourceHeight = info.height;
                r.sourceFps = info.fps; touched = true;
            }
        }
        if (touched) {
            qint64 off = 0;
            for (Segment &s : r.segments) { s.startOffsetMs = off; off += s.durationMs; }
            r.totalMs = off;
            const QModelIndex ix = index(i);
            emit dataChanged(ix, ix);
        }
    }
}

} // namespace core