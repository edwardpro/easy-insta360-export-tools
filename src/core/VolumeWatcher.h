#pragma once
#include <QObject>
#include <QSet>
#include <QTimer>

namespace core {

// Qt has no mount/unmount signals; poll QStorageInfo::mountedVolumes (official approach).
class VolumeWatcher : public QObject {
    Q_OBJECT
public:
    explicit VolumeWatcher(QObject *parent = nullptr);
    void setInterval(int ms);

signals:
    void volumeAdded(const QString &rootPath);
    void volumeRemoved(const QString &rootPath);

private:
    void poll();
    QTimer m_timer;
    QSet<QString> m_known;
    bool m_first = true;
};

} // namespace core