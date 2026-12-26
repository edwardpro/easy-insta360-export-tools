#include "VolumeWatcher.h"
#include <QStorageInfo>

namespace core {

VolumeWatcher::VolumeWatcher(QObject *parent) : QObject(parent) {
    connect(&m_timer, &QTimer::timeout, this, &VolumeWatcher::poll);
    m_timer.start(2000);
    poll();
}

void VolumeWatcher::setInterval(int ms) { m_timer.start(ms); }

void VolumeWatcher::poll() {
    QSet<QString> current;
    const auto volumes = QStorageInfo::mountedVolumes();
    for (const QStorageInfo &v : volumes) {
        if (!v.isValid() || !v.isReady()) continue;
        if (v.isReadOnly() && !v.isRoot()) continue;
        const QString root = v.rootPath();
        // skip system/internal volumes on macOS & Linux
        if (root == QLatin1String("/") || root.startsWith(QLatin1String("/System"))
            || root.startsWith(QLatin1String("/private/var"))) continue;
#ifdef Q_OS_MACOS
        if (!root.startsWith(QLatin1String("/Volumes/"))) continue;
#endif
        current.insert(root);
    }
    if (!m_first) {
        for (const QString &r : current)
            if (!m_known.contains(r)) emit volumeAdded(r);
        for (const QString &r : m_known)
            if (!current.contains(r)) emit volumeRemoved(r);
    }
    m_known = current;
    m_first = false;
}

} // namespace core