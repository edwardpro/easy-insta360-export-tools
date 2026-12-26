// Drives the REAL QML delete flow: menu trigger -> confirmation dialog -> delete button.
// Verifies files removed AND the left list refreshed. Synthetic files only.
#include "../src/core/LibraryController.h"
#include "../src/core/AppSettings.h"
#include "../src/core/TaskManager.h"
#include "../src/core/Scanner.h"
#include "../src/playback/PlaybackController.h"
#include "../src/export/ExportEngine.h"

#include <QApplication>
#include <QQuickStyle>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QDebug>
#include <QTest>

static void touch(const QString &path, qint64 size) {
    QFile f(path);
    f.open(QIODevice::WriteOnly);
    f.resize(size);
    f.close();
}

static QObject *find(QQuickItem *root, const QString &name) {
    return root->findChild<QObject *>(name);
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Mac"));
    QCoreApplication::setOrganizationName(QStringLiteral("xInstaEasyExport-test"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_qml_flow"));
    QCoreApplication::addLibraryPath(QStringLiteral("/opt/homebrew/opt/qt/plugins"));

    QTemporaryDir tmp;
    const QString cam = tmp.path() + QStringLiteral("/DCIM/Camera02");
    QDir().mkpath(cam);
    touch(cam + "/VID_20210301_100000_001.mp4", 1000);
    touch(cam + "/LRV_20210301_100000_001.lrv", 100);
    touch(cam + "/VID_20210301_100100_002.mp4", 1000);
    touch(cam + "/LRV_20210301_100100_002.lrv", 100);

    core::AppSettings settings;
    core::LibraryController library(&settings);
    playback::PlaybackController playback;
    exportengine::ExportEngine exporter;
    core::TaskManager tasks;
    tasks.setExportEngine(&exporter);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskQueued, &tasks, &core::TaskManager::onExportQueued);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskStarted, &tasks, &core::TaskManager::onExportStarted);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskProgress, &tasks, &core::TaskManager::onExportProgress);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskFinished, &tasks, &core::TaskManager::onExportFinished);
    QObject::connect(&library, &core::LibraryController::deleteStarted, &tasks, &core::TaskManager::onDeleteStarted);
    QObject::connect(&library, &core::LibraryController::deleteFinished, &tasks, &core::TaskManager::onDeleteFinished);
    QObject::connect(&library, &core::LibraryController::aboutToDelete, &playback,
                     [&playback](const QString &id) {
        if (playback.loaded() && playback.recording().identify == id) playback.stop();
    });

    qmlRegisterSingletonInstance("InstaImportTest", 1, 0, "Settings", &settings);
    qmlRegisterSingletonInstance("InstaImportTest", 1, 0, "Library", &library);
    qmlRegisterSingletonInstance("InstaImportTest", 1, 0, "Playback", &playback);
    qmlRegisterSingletonInstance("InstaImportTest", 1, 0, "Exporter", &exporter);
    qmlRegisterSingletonInstance("InstaImportTest", 1, 0, "Tasks", &tasks);
    exporter.setLibrary(&library);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(":/styles"));
    engine.loadFromModule("InstaImportTest", "Main");
    if (engine.rootObjects().isEmpty()) { qCritical("QML load failed"); return 1; }
    auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());

    // ---------- phase 1: export flow (real card media, else synthetic) ----------
    const QString card = qEnvironmentVariable("INSTA_CARD");
    {
        QTemporaryDir tmpExport;
        QDir().mkpath(tmpExport.path() + QStringLiteral("/DCIM"));
        QStringList vids;
        if (!card.isEmpty() && QDir(card).exists()) {
            const auto all = core::Scanner::scanDir(card);
            for (const auto &f : all)
                if (f.isVid()) vids << f.path;
            vids.sort();
        }
        const QString ecam = tmpExport.path() + QStringLiteral("/DCIM/Camera02");
        QDir().mkpath(ecam);
        if (vids.size() >= 1) {
            QFile::copy(card + "/DCIM/fileinfo_list.list", tmpExport.path() + "/DCIM/fileinfo_list.list");
            const int n = qMin(2, int(vids.size()));
            for (int i = 0; i < n; ++i) {
                const QString rel = vids[i].mid(card.length());
                const QString dst = tmpExport.path() + rel;
                QDir().mkpath(QFileInfo(dst).absolutePath());
                QFile::copy(vids[i], dst);
            }
        } else {
            // no card media: synthesize two 2s clips with Insta360-style names
            for (int i = 1; i <= 2; ++i) {
                const QString name = QStringLiteral("VID_20210301_10000%1_00%2.mp4").arg(i).arg(i);
                QProcess ff;
                ff.start(QStringLiteral("ffmpeg"), {
                    QStringLiteral("-v"), QStringLiteral("error"),
                    QStringLiteral("-f"), QStringLiteral("lavfi"),
                    QStringLiteral("-i"), QStringLiteral("testsrc2=duration=2:size=320x240:rate=25"),
                    QStringLiteral("-f"), QStringLiteral("lavfi"),
                    QStringLiteral("-i"), QStringLiteral("sine=frequency=440:duration=2"),
                    QStringLiteral("-c:v"), QStringLiteral("libx264"),
                    QStringLiteral("-c:a"), QStringLiteral("aac"),
                    QStringLiteral("-y"), ecam + QLatin1Char('/') + name });
                ff.waitForFinished(30000);
            }
        }
        library.openFolder(tmpExport.path());
        QTest::qWait(500);
        if (library.model()->rowCount() < 1) { qCritical("export phase: no recordings"); return 1; }
        for (int i = 0; i < 20 && library.model()->get(0).totalMs <= 0; ++i) QTest::qWait(250);
        playback.setRecording(library.model()->get(0));
        const qint64 total = library.model()->get(0).totalMs;
        playback.setIn(total / 10);
        playback.setOut(total * 4 / 10);
        QTest::qWait(300);

        auto *exportBtn = win->findChild<QObject *>("exportBtn");
        auto *exportDlg = win->findChild<QObject *>("exportDlg");
        if (!exportBtn || !exportDlg) { qCritical("export QML objects not found"); return 1; }
        QMetaObject::invokeMethod(exportBtn, "clicked");
        QTest::qWait(400);
        if (!exportDlg->property("visible").toBool()) {
            qCritical("EXPORT DIALOG DID NOT OPEN — the reported bug");
            return 1;
        }
        qInfo("export dialog opened");
        auto *dirEdit = exportDlg->findChild<QObject *>("exportDirEdit");
        auto *nameEdit = exportDlg->findChild<QObject *>("exportNameEdit");
        dirEdit->setProperty("text", tmpExport.path());
        nameEdit->setProperty("text", QStringLiteral("qml_export_test.mp4"));

        bool exportOk = false;
        QString exportPath;
        QObject::connect(&exporter, &exportengine::ExportEngine::finished,
                         [&](bool ok, const QString &path, const QString &err) {
            exportOk = ok; exportPath = path;
            qInfo("export finished: ok=%d path=%s err=%s", ok, qPrintable(path), qPrintable(err));
        });
        QMetaObject::invokeMethod(exportDlg, "accept");
        for (int i = 0; i < 120 && !exportOk && exporter.busy(); ++i) QTest::qWait(500);
        QTest::qWait(500);
        const QString outFile = tmpExport.path() + "/qml_export_test.mp4";
        if (!exportOk || !QFile::exists(outFile)) {
            qCritical("EXPORT FAILED OR NO OUTPUT FILE");
            return 1;
        }
        qInfo("EXPORT FLOW PASS: %s (%lld bytes)", qPrintable(outFile), QFileInfo(outFile).size());
        if (tasks.rowCount() < 1) { qCritical("no export task recorded"); return 1; }
        qInfo("task center: %d tasks, export status=%d (expect 2=Done)",
              tasks.rowCount(), tasks.data(tasks.index(0), core::TaskManager::StatusRole).toInt());
        playback.stop();
    }

    // ---------- phase 2: delete flow with synthetic files ----------
    library.openFolder(tmp.path());
    QTest::qWait(300);
    if (library.model()->rowCount() != 1) {
        qCritical("expected 1 recording, got %d", library.model()->rowCount());
        return 1;
    }

    auto *groupList = qobject_cast<QQuickItem *>(win->findChild<QObject *>("groupList"));
    auto *ctxMenu = groupList->findChild<QObject *>("ctxMenu");
    auto *menuItem = ctxMenu->findChild<QObject *>("deleteMenuItem");
    auto *confirmDlg = groupList->findChild<QObject *>("confirmDlg");
    if (!groupList || !ctxMenu || !menuItem || !confirmDlg) {
        qCritical("QML objects not found"); return 1;
    }

    // simulate right-click selection + menu trigger
    ctxMenu->setProperty("targetIdentify", library.model()->recordings().first().identify);
    QMetaObject::invokeMethod(menuItem, "triggered");
    QTest::qWait(300);   // let Qt.callLater open the dialog

    if (!confirmDlg->property("visible").toBool()) {
        qCritical("CONFIRM DIALOG DID NOT OPEN — the reported bug");
        return 1;
    }
    qInfo("confirm dialog opened, info files=%d",
          confirmDlg->property("info").toMap().value("fileCount").toInt());

    auto *deleteBtn = confirmDlg->findChild<QObject *>("deleteBtn");
    if (!deleteBtn) { qCritical("delete button not found"); return 1; }
    QMetaObject::invokeMethod(deleteBtn, "clicked");
    QTest::qWait(500);

    const bool filesGone = !QFile::exists(cam + "/VID_20210301_100000_001.mp4")
                        && !QFile::exists(cam + "/LRV_20210301_100100_002.lrv");
    const int rows = library.model()->rowCount();
    qInfo("RESULT: filesGone=%d listRows=%d tasks=%d (expect 1, 0, >=1)", filesGone, rows, tasks.rowCount());
    return (filesGone && rows == 0 && tasks.rowCount() >= 1) ? 0 : 1;
}