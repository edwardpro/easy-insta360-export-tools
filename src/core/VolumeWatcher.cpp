#include "VolumeWatcher.h"
#include <QStorageInfo>
#include <QDir>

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
        // Candidate removable volumes per platform; the cheap Insta360 pre-check
        // in LibraryController filters out unrelated drives before any deep scan.
#ifdef Q_OS_MACOS
        if (!root.startsWith(QLatin1String("/Volumes/"))) continue;
#elif defined(Q_OS_WIN)
        if (root == QDir::rootPath()) continue;   // skip the system drive
#else
        if (!(root.startsWith(QLatin1String("/media/"))
              || root.startsWith(QLatin1String("/mnt/"))
              || root.startsWith(QLatin1String("/run/media/")))) continue;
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