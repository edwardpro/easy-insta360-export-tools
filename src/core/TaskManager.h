#pragma once
#include <QAbstractListModel>
#include <QDateTime>
#include <QList>

namespace exportengine { class ExportEngine; }

namespace core {

// In-memory task center: exports + deletes since app launch. No persistence.
class TaskManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY countChanged)
public:
    enum Status { Queued = 0, Running = 1, Done = 2, Failed = 3, Cancelled = 4 };
    enum Roles {
        TaskIdRole = Qt::UserRole + 1, TypeRole, TitleRole, StatusRole, StatusTextRole,
        ProgressRole, DetailRole, TimeTextRole, CancellableRole
    };
    explicit TaskManager(QObject *parent = nullptr);

    void setExportEngine(exportengine::ExportEngine *e) { m_exporter = e; }

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int activeCount() const;

    Q_INVOKABLE void cancelTask(int id);

public slots:
    void onExportQueued(int id, const QString &title);
    void onExportStarted(int id, const QString &title);
    void onExportProgress(int id, double pct);
    void onExportFinished(int id, bool ok, const QString &detail);
    void onDeleteStarted(const QString &identify, int fileCount);
    void onDeleteFinished(bool ok, int removed, const QString &error);

signals:
    void countChanged();

private:
    struct Task {
        int id = 0;
        QString type;          // "export" | "delete"
        QString title;
        int status = Queued;
        double progress = 0;
        QString detail;
        QDateTime started;
        QDateTime finished;
    };
    int find(int id) const;
    void touch(int row);
    QList<Task> m_tasks;       // newest first
    int m_nextId = 1;
    int m_currentDeleteId = 0;
    exportengine::ExportEngine *m_exporter = nullptr;
};

} // namespace core