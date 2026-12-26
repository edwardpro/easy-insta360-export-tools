#include "Scanner.h"
#include <QRegularExpression>
#include <QDirIterator>
#include <QFileInfo>
#include <QStandardPaths>
#include <QCoreApplication>

namespace core {

static const QRegularExpression kNameRe(
    QStringLiteral("^(VID|LRV|IMG|PRO_VID|PRO_LRV)_(\\d{8})_(\\d{6})_(?:(\\d{2})_)?(\\d+)\\.(insv|mp4|lrv|insp|dng)$"),
    QRegularExpression::CaseInsensitiveOption);

bool Scanner::parseFileName(const QString &fileName, MediaFile &out) {
    const auto m = kNameRe.match(fileName);
    if (!m.hasMatch()) return false;
    const QString prefix = m.captured(1).toUpper();
    const QString ext = m.captured(6).toLower();
    if (prefix == QLatin1String("VID") || prefix == QLatin1String("PRO_VID"))
        out.kind = FileKind::Vid;
    else if (prefix == QLatin1String("LRV") || prefix == QLatin1String("PRO_LRV"))
        out.kind = FileKind::Lrv;
    else if (prefix == QLatin1String("IMG"))
        out.kind = FileKind::Img;
    else
        out.kind = FileKind::Other;
    out.stamp = QDateTime::fromString(m.captured(2) + m.captured(3),
                                      QStringLiteral("yyyyMMddHHmmss"));
    out.lensCode = m.captured(4).isEmpty() ? -1 : m.captured(4).toInt();
    out.seq = m.captured(5).toInt();
    if (!out.stamp.isValid()) return false;
    // sanity: extension must loosely match kind
    if (out.kind == FileKind::Lrv && ext != QLatin1String("lrv")) return false;
    if (out.kind == FileKind::Vid && ext == QLatin1String("lrv")) return false;
    return true;
}

QList<MediaFile> Scanner::scanDir(const QString &root, int maxDepth) {
    QList<MediaFile> out;
    QDirIterator it(root, QDir::Files | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    const int rootDepth = QDir(root).absolutePath().count(QLatin1Char('/'));
    while (it.hasNext()) {
        it.next();
        const QFileInfo fi = it.fileInfo();
        if (fi.absolutePath().count(QLatin1Char('/')) - rootDepth > maxDepth) continue;
        MediaFile mf;
        if (!parseFileName(fi.fileName(), mf)) continue;
        mf.path = fi.absoluteFilePath();
        mf.size = fi.size();
        mf.mtime = fi.lastModified();
        out.append(mf);
    }
    return out;
}

static QString findTool(const QString &name) {
    const QString appDir = QCoreApplication::applicationDirPath();
    QStringList extra = { appDir,
                          appDir + QStringLiteral("/../bin"),   // Linux AppImage usr/bin
                          QStringLiteral("/opt/homebrew/bin"),
                          QStringLiteral("/usr/local/bin"),
                          QStringLiteral("/usr/bin") };
#ifdef Q_OS_WIN
    const QString exe = name + QStringLiteral(".exe");
    QString p = QStandardPaths::findExecutable(exe, extra);
    if (p.isEmpty()) p = QStandardPaths::findExecutable(exe);
#else
    QString p = QStandardPaths::findExecutable(name, extra);
    if (p.isEmpty()) p = QStandardPaths::findExecutable(name);
#endif
    return p;
}

QString Scanner::ffmpegBinary() { return findTool(QStringLiteral("ffmpeg")); }
QString Scanner::ffprobeBinary() { return findTool(QStringLiteral("ffprobe")); }

} // namespace core