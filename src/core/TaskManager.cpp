#include "TaskManager.h"
#include "../export/ExportEngine.h"
#include <QFileInfo>

namespace core {

TaskManager::TaskManager(QObject *parent) : QAbstractListModel(parent) {}

int TaskManager::rowCount(const QModelIndex &) const { return int(m_tasks.size()); }

int TaskManager::activeCount() const {
    int n = 0;
    for (const Task &t : m_tasks)
        if (t.status == Queued || t.status == Running) ++n;
    return n;
}

int TaskManager::find(int id) const {
    for (int i = 0; i < m_tasks.size(); ++i)
        if (m_tasks[i].id == id) return i;
    return -1;
}

void TaskManager::touch(int row) {
    if (row < 0) return;
    const QModelIndex ix = index(row);
    emit dataChanged(ix, ix);
    emit countChanged();
}

QVariant TaskManager::data(const QModelIndex &index, int role) const {
    if (index.row() < 0 || index.row() >= m_tasks.size()) return {};
    const Task &t = m_tasks[index.row()];
    switch (role) {
    case TaskIdRole: return t.id;
    case TypeRole: return t.type;
    case TitleRole: return t.title;
    case StatusRole: return t.status;
    case StatusTextRole:
        switch (t.status) {
        case Queued: return tr("Queued");
        case Running: return tr("Running");
        case Done: return tr("Done");
        case Failed: return tr("Failed");
        default: return tr("Cancelled");
        }
    case ProgressRole: return t.progress;
    case DetailRole: return t.detail;
    case TimeTextRole: return t.started.toString(QStringLiteral("HH:mm:ss"));
    case CancellableRole: return t.type == QLatin1String("export")
                             && (t.status == Queued || t.status == Running);
    }
    return {};
}

QHash<int, QByteArray> TaskManager::roleNames() const {
    return {
        { TaskIdRole, "taskId" }, { TypeRole, "taskType" }, { TitleRole, "title" },
        { StatusRole, "status" }, { StatusTextRole, "statusText" },
        { ProgressRole, "progress" }, { DetailRole, "detail" },
        { TimeTextRole, "timeText" }, { CancellableRole, "cancellable" },
    };
}

void TaskManager::cancelTask(int id) {
    const int row = find(id);
    if (row < 0) return;
    if (m_tasks[row].type == QLatin1String("export") && m_exporter)
        m_exporter->cancelTask(id);
}

void TaskManager::onExportQueued(int id, const QString &title) {
    beginInsertRows(QModelIndex(), 0, 0);
    Task t; t.id = id; t.type = QStringLiteral("export"); t.title = title;
    t.status = Queued; t.started = QDateTime::currentDateTime();
    m_tasks.prepend(t);
    endInsertRows();
    emit countChanged();
}

void TaskManager::onExportStarted(int id, const QString &title) {
    int row = find(id);
    if (row < 0) { onExportQueued(id, title); row = 0; }
    m_tasks[row].status = Running;
    m_tasks[row].started = QDateTime::currentDateTime();
    touch(row);
}

void TaskManager::onExportProgress(int id, double pct) {
    const int row = find(id);
    if (row < 0) return;
    m_tasks[row].progress = pct;
    const QModelIndex ix = index(row);
    emit dataChanged(ix, ix, { ProgressRole });
}

void TaskManager::onExportFinished(int id, bool ok, const QString &detail) {
    const int row = find(id);
    if (row < 0) return;
    Task &t = m_tasks[row];
    t.status = ok ? Done : (detail == tr("Cancelled") ? Cancelled : Failed);
    t.progress = ok ? 1.0 : t.progress;
    t.detail = detail;
    t.finished = QDateTime::currentDateTime();
    touch(row);
}

void TaskManager::onDeleteStarted(const QString &identify, int fileCount) {
    beginInsertRows(QModelIndex(), 0, 0);
    Task t;
    t.id = m_nextId++;
    t.type = QStringLiteral("delete");
    t.title = QFileInfo(identify).fileName();
    t.status = Running;
    t.started = QDateTime::currentDateTime();
    t.detail = tr("%1 files").arg(fileCount);
    m_currentDeleteId = t.id;
    m_tasks.prepend(t);
    endInsertRows();
    emit countChanged();
}

void TaskManager::onDeleteFinished(bool ok, int removed, const QString &error) {
    const int row = find(m_currentDeleteId);
    if (row < 0) return;
    Task &t = m_tasks[row];
    t.status = ok ? Done : Failed;
    t.progress = ok ? 1.0 : 0;
    t.detail = ok ? tr("Removed %1 files").arg(removed) : error;
    t.finished = QDateTime::currentDateTime();
    touch(row);
}

} // namespace core