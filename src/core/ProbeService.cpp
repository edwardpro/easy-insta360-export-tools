#include "ProbeService.h"
#include "Scanner.h"
#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

namespace core {

ProbeService::ProbeService(QObject *parent) : QObject(parent) {}

ProbeInfo ProbeService::cached(const QString &path) const {
    return m_cache.value(path);
}

void ProbeService::probeAsync(const QString &path) {
    if (m_cache.contains(path) || m_queue.contains(path)) return;
    m_queue.append(path);
    startNext();
}

void ProbeService::startNext() {
    const QString bin = Scanner::ffprobeBinary();
    while (m_running < kMaxConcurrent && !m_queue.isEmpty() && !bin.isEmpty()) {
        const QString path = m_queue.takeFirst();
        ++m_running;
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, this, [this, p, path](int code, QProcess::ExitStatus) {
            ProbeInfo info;
            if (code == 0) {
                const auto doc = QJsonDocument::fromJson(p->readAllStandardOutput());
                const auto obj = doc.object();
                const auto fmt = obj.value(QLatin1String("format")).toObject();
                info.durationMs = qint64(fmt.value(QLatin1String("duration")).toString().toDouble() * 1000);
                const auto streams = obj.value(QLatin1String("streams")).toArray();
                for (const auto &sv : streams) {
                    const auto s = sv.toObject();
                    if (s.value(QLatin1String("codec_type")).toString() == QLatin1String("video")) {
                        info.width = s.value(QLatin1String("width")).toInt();
                        info.height = s.value(QLatin1String("height")).toInt();
                        info.codec = s.value(QLatin1String("codec_name")).toString();
                        const QStringList fr = s.value(QLatin1String("avg_frame_rate")).toString().split(QLatin1Char('/'));
                        if (fr.size() == 2 && fr[1].toDouble() > 0)
                            info.fps = fr[0].toDouble() / fr[1].toDouble();
                        break;
                    }
                }
                info.valid = info.durationMs > 0;
            }
            m_cache.insert(path, info);
            --m_running;
            p->deleteLater();
            emit probed(path, info);
            startNext();
        });
        p->start(bin, { QStringLiteral("-v"), QStringLiteral("error"),
                        QStringLiteral("-show_entries"),
                        QStringLiteral("format=duration:stream=codec_name,codec_type,width,height,avg_frame_rate"),
                        QStringLiteral("-of"), QStringLiteral("json"), path });
    }
}

ProbeInfo ProbeService::probeSync(const QString &path) {
    QProcess p;
    p.start(Scanner::ffprobeBinary(),
            { QStringLiteral("-v"), QStringLiteral("error"),
              QStringLiteral("-show_entries"),
              QStringLiteral("format=duration:stream=codec_name,codec_type,width,height,avg_frame_rate"),
              QStringLiteral("-of"), QStringLiteral("json"), path });
    if (!p.waitForFinished(15000)) return {};
    ProbeInfo info;
    const auto obj = QJsonDocument::fromJson(p.readAllStandardOutput()).object();
    const auto fmt = obj.value(QLatin1String("format")).toObject();
    info.durationMs = qint64(fmt.value(QLatin1String("duration")).toString().toDouble() * 1000);
    for (const auto &sv : obj.value(QLatin1String("streams")).toArray()) {
        const auto s = sv.toObject();
        if (s.value(QLatin1String("codec_type")).toString() == QLatin1String("video")) {
            info.width = s.value(QLatin1String("width")).toInt();
            info.height = s.value(QLatin1String("height")).toInt();
            info.codec = s.value(QLatin1String("codec_name")).toString();
            const QStringList fr = s.value(QLatin1String("avg_frame_rate")).toString().split(QLatin1Char('/'));
            if (fr.size() == 2 && fr[1].toDouble() > 0)
                info.fps = fr[0].toDouble() / fr[1].toDouble();
            break;
        }
    }
    info.valid = info.durationMs > 0;
    return info;
}

} // namespace core