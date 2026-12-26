#include "LibraryController.h"
#include "Scanner.h"
#include "CardIndexReader.h"
#include "Grouper.h"
#include "AppSettings.h"
#include <QDir>
#include <QProcess>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QPointer>
#include <QDebug>

namespace core {

// Cheap pre-check so we never deep-scan unrelated large drives (e.g. backup SSDs).
static bool looksLikeInsta360Card(const QString &root) {
    if (CardIndexReader::exists(root)) return true;
    QDir dcim(root + QStringLiteral("/DCIM"));
    if (!dcim.exists()) return false;
    const auto entries = dcim.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &e : entries)
        if (e.startsWith(QLatin1String("Camera")) && e.size() > 6) return true;  // CameraNN
    return false;
}

LibraryController::LibraryController(AppSettings *settings, QObject *parent)
    : QObject(parent), m_settings(settings) {
    connect(&m_probe, &ProbeService::probed, this,
            [this](const QString &path, const ProbeInfo &info) {
        m_model.updateProbe(path, info);
    });
    connect(&m_watcher, &VolumeWatcher::volumeAdded, this, [this](const QString &root) {
        // auto-detect Insta360 cards
        if (looksLikeInsta360Card(root)) {
            if (!m_sources.contains(root)) { m_sources.append(root); emit sourcesChanged(); }
            emit cardDetected(root);
            if (m_currentSource.isEmpty()) scan(root);
        }
    });
    connect(&m_watcher, &VolumeWatcher::volumeRemoved, this, [this](const QString &root) {
        m_sources.removeAll(root);
        emit sourcesChanged();
        if (m_currentSource == root) {
            m_currentSource.clear();
            m_model.setRecordings({});
            emit sourceChanged();
        }
    });
    // initial volumes (watcher's first poll is silent)
    const auto volumes = QStorageInfo::mountedVolumes();
    for (const QStorageInfo &v : volumes) {
        const QString root = v.rootPath();
#ifdef Q_OS_MACOS
        if (!root.startsWith(QLatin1String("/Volumes/"))) continue;
#endif
        if (root == QLatin1String("/")) continue;
        if (looksLikeInsta360Card(root)) {
            m_sources.append(root);
            if (m_currentSource.isEmpty()) scan(root);
        }
    }
    emit sourcesChanged();
    connect(&m_storageTimer, &QTimer::timeout, this, &LibraryController::refreshStorage);
    m_storageTimer.start(5000);
    refreshStorage();
}

void LibraryController::refreshStorage() {
    QString text;
    if (!m_currentSource.isEmpty()) {
        QStorageInfo si(m_currentSource);
        si.refresh();
        if (si.isValid() && si.bytesTotal() > 0) {
            const double total = double(si.bytesTotal()) / 1e9;
            const double used = double(si.bytesTotal() - si.bytesAvailable()) / 1e9;
            text = QStringLiteral("%1/%2 GB")
                     .arg(used, 0, 'f', 1).arg(total, 0, 'f', 1);
        }
    }
    if (text != m_storageText) {
        m_storageText = text;
        emit storageChanged();
    }
}

void LibraryController::openFolder(const QString &path) {
    if (path.isEmpty()) return;
    if (!m_sources.contains(path)) { m_sources.append(path); emit sourcesChanged(); }
    scan(path);
}

void LibraryController::refresh() {
    if (!m_currentSource.isEmpty()) scan(m_currentSource);
}

QVariantMap LibraryController::recordingFileInfo(const QString &identify) const {
    for (const Recording &r : m_model.recordings()) {
        if (r.identify != identify) continue;
        int files = 0;
        qint64 bytes = 0;
        for (const Segment &s : r.segments) {
            if (s.hasVid()) { ++files; bytes += s.vid.size; }
            if (s.hasLrv()) { ++files; bytes += s.lrv.size; }
        }
        return {
            { QStringLiteral("identify"), identify },
            { QStringLiteral("dateText"), r.start.toString(QStringLiteral("yyyy-MM-dd HH:mm")) },
            { QStringLiteral("segmentCount"), int(r.segments.size()) },
            { QStringLiteral("fileCount"), files },
            { QStringLiteral("totalBytes"), bytes },
        };
    }
    return {};
}

bool LibraryController::requestDeleteRecording(const QString &identify) {
    emit aboutToDelete(identify);   // main.cpp stops playback if this group is playing
    return deleteRecordingFiles(identify);
}

bool LibraryController::deleteRecordingFiles(const QString &identify) {
    QStringList paths;
    QString thumb;
    for (const Recording &r : m_model.recordings()) {
        if (r.identify != identify) continue;
        for (const Segment &s : r.segments) {
            if (s.hasVid()) paths << s.vid.path;
            if (s.hasLrv()) paths << s.lrv.path;
        }
        thumb = r.thumbnailPath;
        break;
    }
    qInfo("deleteRecordingFiles: identify=%s files=%d", qPrintable(identify), int(paths.size()));
    if (paths.isEmpty()) {
        emit deleteFinished(false, 0, tr("Recording not found"));
        return false;
    }
    emit deleteStarted(identify, int(paths.size()));
    int removed = 0;
    QStringList failed;
    for (const QString &p : paths) {
        if (QFile::remove(p) && !QFileInfo::exists(p)) ++removed;
        else failed << QFileInfo(p).fileName();
    }
    if (!thumb.isEmpty()) QFile::remove(thumb);
    qInfo("deleteRecordingFiles: removed=%d failed=%d, refreshing list", removed, int(failed.size()));
    refresh();
    if (failed.isEmpty()) {
        emit deleteFinished(true, removed, QString());
        return true;
    }
    emit deleteFinished(false, removed, tr("Failed to delete: %1").arg(failed.join(QStringLiteral(", "))));
    return false;
}

QString LibraryController::thumbCacheDir() const {
    const QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                    + QStringLiteral("/thumbs");
    QDir().mkpath(d);
    return d;
}

void LibraryController::scan(const QString &root) {
    m_currentSource = root;
    emit sourceChanged();
    m_scanning = true;
    emit scanningChanged();

    const QList<MediaFile> files = Scanner::scanDir(root);
    const QHash<QString, IndexMeta> index = CardIndexReader::read(root);
    GroupOptions opt;
    if (m_settings) opt.gapThresholdSec = m_settings->gapThresholdSec();
    QList<Recording> recs = Grouper::group(files, index, opt);

    // fill durations missing from index via ffprobe (async)
    for (const Recording &r : recs)
        for (const Segment &s : r.segments)
            if (s.durationMs <= 0 && s.hasVid()) m_probe.probeAsync(s.vid.path);

    m_model.setRecordings(recs);
    for (const Recording &r : recs) ensureThumbnail(r);

    m_scanning = false;
    emit scanningChanged();
    refreshStorage();
    emit scanFinished(int(recs.size()), int(files.size()));
}

void LibraryController::ensureThumbnail(const Recording &rec) {
    if (rec.segments.isEmpty()) return;
    const QString src = rec.segments.first().previewPath();
    if (src.isEmpty()) return;
    const QString key = QString::fromUtf8(QCryptographicHash::hash(
        src.toUtf8(), QCryptographicHash::Md5).toHex());
    const QString out = thumbCacheDir() + QLatin1Char('/') + key + QStringLiteral(".jpg");
    if (QFileInfo::exists(out)) {
        m_model.updateThumbnail(rec.identify, out);
        return;
    }
    if (m_thumbPending.contains(rec.identify)) return;
    m_thumbPending.insert(rec.identify);
    const QString bin = Scanner::ffmpegBinary();
    if (bin.isEmpty()) return;
    auto *p = new QProcess(this);
    const QString identify = rec.identify;
    connect(p, &QProcess::finished, this, [this, p, identify, out](int code, QProcess::ExitStatus) {
        m_thumbPending.remove(identify);
        if (code == 0 && QFileInfo::exists(out))
            m_model.updateThumbnail(identify, out);
        p->deleteLater();
    });
    p->start(bin, { QStringLiteral("-v"), QStringLiteral("error"),
                    QStringLiteral("-ss"), QStringLiteral("0"),
                    QStringLiteral("-i"), src,
                    QStringLiteral("-frames:v"), QStringLiteral("1"),
                    QStringLiteral("-vf"), QStringLiteral("scale=320:-2"),
                    QStringLiteral("-y"), out });
}

} // namespace core