#pragma once
#include "MediaModel.h"
#include <QObject>
#include <QHash>

class QProcess;

namespace core {

// ffprobe-backed metadata probing with in-memory cache (SQLite persistence later).
class ProbeService : public QObject {
    Q_OBJECT
public:
    explicit ProbeService(QObject *parent = nullptr);
    void probeAsync(const QString &path);
    ProbeInfo cached(const QString &path) const;
    // Synchronous probe (tests / export planning).
    static ProbeInfo probeSync(const QString &path);

signals:
    void probed(const QString &path, const core::ProbeInfo &info);

private:
    void startNext();
    QHash<QString, ProbeInfo> m_cache;
    QStringList m_queue;
    int m_running = 0;
    static constexpr int kMaxConcurrent = 4;
};

} // namespace core