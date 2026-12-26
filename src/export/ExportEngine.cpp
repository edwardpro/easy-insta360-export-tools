#include "ExportEngine.h"
#include "../core/Scanner.h"
#include "../core/LibraryController.h"
#include "../core/RecordingListModel.h"
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

namespace exportengine {

ExportEngine::ExportEngine(QObject *parent) : QObject(parent) {}

QVariantList ExportEngine::resolutionOptions(int sourceHeight) {
    QVariantList out;
    if (sourceHeight <= 0) sourceHeight = 1080;
    out.append(QVariantMap{
        { QStringLiteral("label"), QObject::tr("Source (%1p)").arg(sourceHeight) },
        { QStringLiteral("height"), 0 } });
    const QList<QPair<QString, int>> ladder = {
        { QStringLiteral("2K"), 1440 }, { QStringLiteral("1080p"), 1080 },
        { QStringLiteral("720p"), 720 }, { QStringLiteral("540p"), 540 } };
    for (const auto &t : ladder) {
        if (t.second < sourceHeight)
            out.append(QVariantMap{ { QStringLiteral("label"), t.first },
                                    { QStringLiteral("height"), t.second } });
    }
    return out;
}

QString ExportEngine::suggestFileName(const QString &sourceDate, qint64 durationMs) {
    const QString now = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    const qint64 secs = (durationMs + 500) / 1000;
    QString base = QStringLiteral("%1_%2_%3s").arg(sourceDate, now).arg(secs);
    if (base.startsWith(QLatin1Char('_'))) base = now + QStringLiteral("_%1s").arg(secs);
    return base + QStringLiteral(".mp4");
}

QString ExportEngine::detectEncoder() {
    QProcess p;
    p.start(core::Scanner::ffmpegBinary(), { QStringLiteral("-hide_banner"), QStringLiteral("-encoders") });
    if (!p.waitForFinished(8000)) return QStringLiteral("libx264");
    const QString list = QString::fromUtf8(p.readAllStandardOutput());
#ifdef Q_OS_MACOS
    if (list.contains(QLatin1String("h264_videotoolbox"))) return QStringLiteral("h264_videotoolbox");
#elif defined(Q_OS_WIN)
    if (list.contains(QLatin1String("h264_nvenc"))) return QStringLiteral("h264_nvenc");
    if (list.contains(QLatin1String("h264_qsv"))) return QStringLiteral("h264_qsv");
#else
    if (list.contains(QLatin1String("h264_vaapi"))) return QStringLiteral("h264_vaapi");
#endif
    return QStringLiteral("libx264");
}

QString ExportEngine::videoEncoderArgs() const {
    if (m_encoder == QLatin1String("libx264")) {
        const int crf = m_quality == 0 ? 18 : (m_quality == 2 ? 28 : 23);
        return QStringLiteral("-c:v libx264 -crf %1 -preset medium").arg(crf);
    }
    // hardware encoders: bitrate-based quality (roughly 0.08 bit/pixel)
    const int h = m_job.targetHeight > 0 ? m_job.targetHeight : m_job.rec.sourceHeight;
    const int w = h * 16 / 9;
    const double fps = m_job.rec.sourceFps > 0 ? m_job.rec.sourceFps : 30;
    const double factor = m_quality == 0 ? 1.5 : (m_quality == 2 ? 0.6 : 1.0);
    const qint64 bps = qMax<qint64>(2000000, qint64(w * h * fps * 0.08 * factor));
    return QStringLiteral("-c:v %1 -b:v %2").arg(m_encoder).arg(bps);
}

void ExportEngine::startExportByIdentify(const QString &identify, qint64 inMs, qint64 outMs,
                                         const QString &dir, const QString &fileName,
                                         int targetHeight, int quality, bool copyAudio) {
    if (!m_library) { emit finished(false, {}, tr("Library not available")); return; }
    const auto recs = m_library->model()->recordings();
    for (const core::Recording &r : recs) {
        if (r.identify == identify) {
            startExport(r, inMs, outMs, dir, fileName, targetHeight, quality, copyAudio);
            return;
        }
    }
    emit finished(false, {}, tr("Recording not found"));
}

void ExportEngine::startExport(const core::Recording &rec, qint64 inMs, qint64 outMs,
                               const QString &dir, const QString &fileName, int targetHeight,
                               int quality, bool copyAudio) {
    if (rec.segments.isEmpty() || outMs <= inMs) { emit finished(false, {}, tr("Invalid selection")); return; }
    if (core::Scanner::ffmpegBinary().isEmpty()) { emit finished(false, {}, tr("ffmpeg not found")); return; }
    if (!rec.exportable) { emit finished(false, {}, tr("Original VID files missing for this recording")); return; }

    QueuedJob q;
    q.job = { rec, inMs, outMs, dir, fileName, targetHeight };
    q.taskId = m_nextTaskId++;
    q.title = fileName;
    q.quality = quality;
    q.copyAudio = copyAudio;
    if (m_busy) {
        m_queue.append(q);
        emit taskQueued(q.taskId, q.title);
        return;
    }
    beginJob(q);
}

void ExportEngine::beginJob(const QueuedJob &q) {
    m_job = q.job;
    m_currentTaskId = q.taskId;
    m_cancelled = false;
    m_quality = qBound(0, q.quality, 2);
    m_copyAudio = q.copyAudio;
    m_encoder = m_job.targetHeight > 0 ? detectEncoder() : QString();
    m_tmp = new QTemporaryDir();
    if (!m_tmp->isValid()) { fail(tr("Cannot create temp directory")); return; }

    // plan parts: intersect [in,out] with each segment
    m_parts.clear(); m_partFiles.clear(); m_partIndex = 0; m_doneMs = 0;
    for (const core::Segment &s : m_job.rec.segments) {
        const qint64 sEnd = s.startOffsetMs + s.durationMs;
        const qint64 a = qMax(m_job.inMs, s.startOffsetMs), b = qMin(m_job.outMs, sEnd);
        if (b > a) m_parts.append({ s.vid.path, a - s.startOffsetMs, b - a });
    }
    if (m_parts.isEmpty()) { fail(tr("Selection contains no media")); return; }

    QDir().mkpath(m_job.dir);
    m_busy = true; m_progress = 0;
    emit busyChanged(); emit progressChanged();
    m_statusText = tr("Exporting…"); emit statusTextChanged();
    emit taskStarted(m_currentTaskId, q.title);
    runNextPart();
}

void ExportEngine::finishJob(bool ok, const QString &outPath, const QString &err) {
    m_busy = false; emit busyChanged();
    m_statusText = ok ? tr("Done") : err; emit statusTextChanged();
    const int taskId = m_currentTaskId;
    m_currentTaskId = 0;
    cleanup();
    emit finished(ok, outPath, err);
    if (taskId) emit taskFinished(taskId, ok, ok ? outPath : err);
    if (!m_queue.isEmpty()) beginJob(m_queue.takeFirst());
}

void ExportEngine::cancelTask(int taskId) {
    if (taskId == m_currentTaskId) { cancel(); return; }
    for (int i = 0; i < m_queue.size(); ++i) {
        if (m_queue[i].taskId == taskId) {
            m_queue.removeAt(i);
            emit taskFinished(taskId, false, tr("Cancelled"));
            return;
        }
    }
}

void ExportEngine::runNextPart() {
    if (m_partIndex >= m_parts.size()) { runConcat(); return; }
    const Part &p = m_parts[m_partIndex];
    const QString out = m_tmp->filePath(QStringLiteral("part_%1.mp4").arg(m_partIndex));
    QStringList args = { QStringLiteral("-hide_banner"), QStringLiteral("-v"), QStringLiteral("error"),
                         QStringLiteral("-ss"), QString::number(p.inMs / 1000.0, 'f', 3),
                         QStringLiteral("-t"), QString::number(p.lenMs / 1000.0, 'f', 3),
                         QStringLiteral("-i"), p.src };
    if (m_job.targetHeight <= 0) {
        args << QStringLiteral("-c") << QStringLiteral("copy")
             << QStringLiteral("-avoid_negative_ts") << QStringLiteral("make_zero");
    } else {
        args << QStringLiteral("-vf") << QStringLiteral("scale=-2:%1").arg(m_job.targetHeight)
             << videoEncoderArgs().split(QLatin1Char(' '));
        if (m_copyAudio)
            args << QStringLiteral("-c:a") << QStringLiteral("copy");
        else
            args << QStringLiteral("-c:a") << QStringLiteral("aac") << QStringLiteral("-b:a") << QStringLiteral("192k");
    }
    args << QStringLiteral("-progress") << QStringLiteral("pipe:1")
         << QStringLiteral("-y") << out;

    m_proc = new QProcess(this);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, [this]() {
        const QString txt = QString::fromUtf8(m_proc->readAllStandardOutput());
        static const QRegularExpression re(QStringLiteral("out_time_ms=(\\d+)"));
        const auto m = re.match(txt);
        if (m.hasMatch()) {
            const qint64 cur = m_doneMs + m.captured(1).toLongLong() / 1000;
            const qint64 total = m_job.outMs - m_job.inMs;
            m_progress = total > 0 ? qBound(0.0, double(cur) / total, 0.99) : 0;
            emit progressChanged();
            emit taskProgress(m_currentTaskId, m_progress);
        }
    });
    connect(m_proc, &QProcess::finished, this, [this, out](int code, QProcess::ExitStatus st) {
        m_proc->deleteLater(); m_proc = nullptr;
        if (m_cancelled) return;
        if (st != QProcess::NormalExit || code != 0) { fail(tr("ffmpeg failed (part %1)").arg(m_partIndex + 1)); return; }
        m_doneMs += m_parts[m_partIndex].lenMs;
        m_partFiles.append(out);
        ++m_partIndex;
        runNextPart();
    });
    m_proc->start(core::Scanner::ffmpegBinary(), args);
}

void ExportEngine::runConcat() {
    m_statusText = tr("Merging…"); emit statusTextChanged();
    const QString listPath = m_tmp->filePath(QStringLiteral("concat.txt"));
    QFile lf(listPath);
    if (!lf.open(QIODevice::WriteOnly | QIODevice::Text)) { fail(tr("Cannot write concat list")); return; }
    QTextStream ts(&lf);
    for (const QString &f : m_partFiles)
        ts << "file '" << QString(f).replace(QLatin1Char('\''), QLatin1String("'\\''")) << "'\n";
    lf.close();

    QString finalPath = QDir(m_job.dir).filePath(m_job.fileName);
    int n = 1;
    while (QFileInfo::exists(finalPath)) {
        const QString base = m_job.fileName.section(QLatin1Char('.'), 0, -2);
        finalPath = QDir(m_job.dir).filePath(QStringLiteral("%1_%2.mp4").arg(base).arg(n++));
    }
    const QString tmpOut = m_tmp->filePath(QStringLiteral("final.mp4"));
    QStringList args = { QStringLiteral("-hide_banner"), QStringLiteral("-v"), QStringLiteral("error"),
                         QStringLiteral("-f"), QStringLiteral("concat"),
                         QStringLiteral("-safe"), QStringLiteral("0"),
                         QStringLiteral("-i"), listPath,
                         QStringLiteral("-c"), QStringLiteral("copy"),
                         QStringLiteral("-movflags"), QStringLiteral("+faststart"),
                         QStringLiteral("-y"), tmpOut };
    m_proc = new QProcess(this);
    connect(m_proc, &QProcess::finished, this, [this, tmpOut, finalPath](int code, QProcess::ExitStatus st) {
        m_proc->deleteLater(); m_proc = nullptr;
        if (m_cancelled) return;
        if (st != QProcess::NormalExit || code != 0) { fail(tr("ffmpeg failed (merge)")); return; }
        if (!QFile::rename(tmpOut, finalPath)) { fail(tr("Cannot move result to target directory")); return; }
        m_progress = 1.0; emit progressChanged();
        finishJob(true, finalPath, QString());
    });
    m_proc->start(core::Scanner::ffmpegBinary(), args);
}

void ExportEngine::cancel() {
    if (!m_busy) return;
    m_cancelled = true;
    if (m_proc) { m_proc->kill(); m_proc->waitForFinished(3000); }
    finishJob(false, QString(), tr("Cancelled"));
}

void ExportEngine::fail(const QString &err) {
    finishJob(false, QString(), err);
}

void ExportEngine::cleanup() {
    if (m_tmp) { m_tmp->remove(); delete m_tmp; m_tmp = nullptr; }
    m_partFiles.clear(); m_parts.clear();
}

} // namespace exportengine