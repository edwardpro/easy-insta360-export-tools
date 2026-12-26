#pragma once
#include "MediaModel.h"
#include <QAbstractListModel>

namespace core {

class RecordingListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
public:
    enum Roles {
        IdentifyRole = Qt::UserRole + 1, DurationTextRole, DateTextRole,
        SegmentCountRole, ThumbnailRole, WidthRole, HeightRole, FpsRole,
        ModelRole, CompleteRole, ExportableRole, TotalMsRole, MissingLrvRole
    };
    explicit RecordingListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setRecordings(const QList<Recording> &recs);
    const QList<Recording> &recordings() const { return m_recs; }
    Q_INVOKABLE core::Recording get(int i) const;
    Q_INVOKABLE QVariantMap getMap(int i) const;
    void updateThumbnail(const QString &identify, const QString &path);
    void updateProbe(const QString &path, const ProbeInfo &info);

signals:
    void countChanged();

private:
    static QString formatDuration(qint64 ms);
    QList<Recording> m_recs;
};

} // namespace core