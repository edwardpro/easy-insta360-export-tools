#pragma once
#include <QObject>
#include <QSettings>

namespace core {

class AppSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY changed)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY changed)
    Q_PROPERTY(int gapThresholdSec READ gapThresholdSec WRITE setGapThresholdSec NOTIFY changed)
    Q_PROPERTY(bool muteFast READ muteFast WRITE setMuteFast NOTIFY changed)
    Q_PROPERTY(QString lastExportDir READ lastExportDir WRITE setLastExportDir NOTIFY changed)
public:
    explicit AppSettings(QObject *parent = nullptr);

    QString theme() const;              // system | light | dark
    void setTheme(const QString &v);
    QString language() const;           // system | en | fr | zh_CN | ja | zh_TW
    void setLanguage(const QString &v);
    int gapThresholdSec() const;
    void setGapThresholdSec(int v);
    bool muteFast() const;
    void setMuteFast(bool v);
    QString lastExportDir() const;
    void setLastExportDir(const QString &v);

signals:
    void changed();

private:
    QSettings m_s;
};

} // namespace core