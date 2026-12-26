#pragma once
#include "../core/MediaModel.h"
#include <QObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QVariantList>

namespace core { class LibraryController; }

namespace exportengine {

struct ExportJob {
    core::Recording rec;
    qint64 inMs = 0, outMs = 0;
    QString dir, fileName;
    int targetHeight = 0;      // 0 = source (lossless copy)
};

class ExportEngine : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
public:
    explicit ExportEngine(QObject *parent = nullptr);
    void setLibrary(core::LibraryController *lib) { m_library = lib; }

    bool busy() const { return m_busy; }
    double progress() const { return m_progress; }
    QString statusText() const { return m_statusText; }

    // Resolution ladder: source as max, then 2K/1080p/720p/540p below it.
    Q_INVOKABLE static QVariantList resolutionOptions(int sourceHeight);
    Q_INVOKABLE static QString suggestFileName(const QString &sourceDate, qint64 durationMs);

    Q_INVOKABLE void startExport(const core::Recording &rec, qint64 inMs, qint64 outMs,
                                 const QString &dir, const QString &fileName, int targetHeight,
                                 int quality = 1, bool copyAudio = false);
    // QML-safe entry: plain types only; resolves the Recording from the library.
    Q_INVOKABLE void startExportByIdentify(const QString &identify, qint64 inMs, qint64 outMs,
                                           const QString &dir, const QString &fileName,
                                           int targetHeight, int quality = 1, bool copyAudio = false);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void cancelTask(int taskId);

signals:
    void busyChanged();
    void progressChanged();
    void statusTextChanged();
    void finished(bool ok, const QString &outPath, const QString &error);
    void taskQueued(int taskId, const QString &title);
    void taskStarted(int taskId, const QString &title);
    void taskProgress(int taskId, double pct);
    void taskFinished(int taskId, bool ok, const QString &detail);

private:
    struct Part { QString src; qint64 inMs, lenMs; };
    struct QueuedJob { ExportJob job; int taskId; QString title; int quality; bool copyAudio; };
    void beginJob(const QueuedJob &q);
    void finishJob(bool ok, const QString &outPath, const QString &err);
    void runNextPart();
    void runConcat();
    void fail(const QString &err);
    void cleanup();
    QString videoEncoderArgs() const;
    static QString detectEncoder();

    bool m_busy = false;
    double m_progress = 0;
    QString m_statusText;
    ExportJob m_job;
    QList<Part> m_parts;
    int m_partIndex = 0;
    QStringList m_partFiles;
    QTemporaryDir *m_tmp = nullptr;
    QProcess *m_proc = nullptr;
    qint64 m_doneMs = 0;
    QString m_encoder;
    int m_quality = 1;       // 0 high / 1 default / 2 low
    bool m_copyAudio = false;
    core::LibraryController *m_library = nullptr;
    QList<QueuedJob> m_queue;
    int m_nextTaskId = 1;
    int m_currentTaskId = 0;
    bool m_cancelled = false;
};

} // namespace exportengine