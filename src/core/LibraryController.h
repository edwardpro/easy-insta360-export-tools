#pragma once
#include "RecordingListModel.h"
#include "ProbeService.h"
#include "VolumeWatcher.h"
#include <QObject>
#include <QTimer>

namespace core {

class AppSettings;

// Orchestrates: volume watching -> scan -> index read -> grouping -> thumbnails.
class LibraryController : public QObject {
    Q_OBJECT
    Q_PROPERTY(core::RecordingListModel* model READ model CONSTANT)
    Q_PROPERTY(QString currentSource READ currentSource NOTIFY sourceChanged)
    Q_PROPERTY(QString storageText READ storageText NOTIFY storageChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(QStringList sources READ sources NOTIFY sourcesChanged)
public:
    explicit LibraryController(AppSettings *settings = nullptr, QObject *parent = nullptr);

    RecordingListModel *model() { return &m_model; }
    QString currentSource() const { return m_currentSource; }
    QString storageText() const { return m_storageText; }
    bool scanning() const { return m_scanning; }
    QStringList sources() const { return m_sources; }

    Q_INVOKABLE void openFolder(const QString &path);
    Q_INVOKABLE void refresh();

    // Info for the delete-confirmation dialog.
    Q_INVOKABLE QVariantMap recordingFileInfo(const QString &identify) const;
    // Single entry point: stops playback of the group if needed, deletes all
    // VID+LRV files, verifies removal, refreshes the list, emits deleteFinished.
    Q_INVOKABLE bool requestDeleteRecording(const QString &identify);
    // Permanently removes all VID+LRV files of the recording, then rescans.
    Q_INVOKABLE bool deleteRecordingFiles(const QString &identify);

signals:
    void sourceChanged();
    void storageChanged();
    void scanningChanged();
    void sourcesChanged();
    void scanFinished(int groupCount, int fileCount);
    void cardDetected(const QString &root);
    void aboutToDelete(const QString &identify);
    void deleteStarted(const QString &identify, int fileCount);
    void deleteFinished(bool ok, int removed, const QString &error);

private:
    void scan(const QString &root);
    void refreshStorage();
    void ensureThumbnail(const Recording &rec);
    QString thumbCacheDir() const;

    RecordingListModel m_model;
    ProbeService m_probe;
    VolumeWatcher m_watcher;
    AppSettings *m_settings = nullptr;
    QString m_currentSource;
    QString m_storageText;
    QStringList m_sources;
    bool m_scanning = false;
    QSet<QString> m_thumbPending;
    QTimer m_storageTimer;
};

} // namespace core