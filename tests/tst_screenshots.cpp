// Captures real UI screenshots (grabWindow, no screen-recording permission needed).
// Generates demo media, drives the app through its main states, saves PNGs.
#include "../src/core/LibraryController.h"
#include "../src/core/AppSettings.h"
#include "../src/core/TaskManager.h"
#include "../src/core/Scanner.h"
#include "../src/playback/PlaybackController.h"
#include "../src/export/ExportEngine.h"

#include <QApplication>
#include <QQuickStyle>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QQuickItem>
#include <QTimer>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QDebug>
#include <QTest>

static void genClip(const QString &dst, int hue, bool proxy) {
    QProcess ff;
    QStringList args = { QStringLiteral("-v"), QStringLiteral("error"),
                         QStringLiteral("-f"), QStringLiteral("lavfi"),
                         QStringLiteral("-i"), QStringLiteral("testsrc2=duration=3:size=1280x720:rate=25"),
                         QStringLiteral("-f"), QStringLiteral("lavfi"),
                         QStringLiteral("-i"), QStringLiteral("sine=frequency=440:duration=3"),
                         QStringLiteral("-vf"), QStringLiteral("hue=h=%1%2").arg(hue).arg(proxy ? ",scale=640:360" : ""),
                         QStringLiteral("-c:v"), QStringLiteral("libx264"),
                         QStringLiteral("-c:a"), QStringLiteral("aac"),
                         QStringLiteral("-f"), QStringLiteral("mp4"),
                         QStringLiteral("-y"), dst };
    ff.start(QStringLiteral("ffmpeg"), args);
    ff.waitForFinished(60000);
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Mac"));
    QCoreApplication::setOrganizationName(QStringLiteral("xInstaEasyExport-shot"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_screenshots"));
    QCoreApplication::addLibraryPath(QStringLiteral("/opt/homebrew/opt/qt/plugins"));

    const QString outDir = argc > 1 ? QString::fromLocal8Bit(argv[1])
                                    : QStringLiteral("docs/screenshots");
    QDir().mkpath(outDir);

    // demo media: 3 recordings (2+1+2 segments), VID + LRV each
    QTemporaryDir demo;
    const QString cam = demo.path() + QStringLiteral("/DCIM/Camera01");
    QDir().mkpath(cam);
    struct Spec { const char *stamp; int seq; int hue; };
    const Spec specs[] = {
        {"20260101_100000", 1, 0}, {"20260101_100100", 2, 0},
        {"20260101_110000", 3, 120},
        {"20260101_120000", 4, 240}, {"20260101_120100", 5, 240},
    };
    for (const auto &s : specs) {
        const QString base = QStringLiteral("%1/VID_%2_00%3").arg(cam, s.stamp).arg(s.seq);
        genClip(base + ".mp4", s.hue, false);
        genClip(QStringLiteral("%1/LRV_%2_00%3.lrv").arg(cam, s.stamp).arg(s.seq), s.hue, true);
    }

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
    exporter.setLibrary(&library);

    qmlRegisterSingletonInstance("InstaImportShot", 1, 0, "Settings", &settings);
    qmlRegisterSingletonInstance("InstaImportShot", 1, 0, "Library", &library);
    qmlRegisterSingletonInstance("InstaImportShot", 1, 0, "Playback", &playback);
    qmlRegisterSingletonInstance("InstaImportShot", 1, 0, "Exporter", &exporter);
    qmlRegisterSingletonInstance("InstaImportShot", 1, 0, "Tasks", &tasks);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(":/styles"));
    engine.loadFromModule("InstaImportShot", "Main");
    if (engine.rootObjects().isEmpty()) { qCritical("QML load failed"); return 1; }
    auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    win->setWidth(1440); win->setHeight(900);

    auto shot = [&](const QString &name) {
        QTest::qWait(250);
        const QImage img = win->grabWindow();
        img.save(outDir + QLatin1Char('/') + name + QStringLiteral(".png"));
        qInfo("saved %s", qPrintable(name));
    };

    library.openFolder(demo.path());
    for (int i = 0; i < 40 && library.model()->rowCount() < 3; ++i) QTest::qWait(250);
    QTest::qWait(2500);   // thumbnails + probes
    playback.setRecording(library.model()->get(0));
    QTest::qWait(1500);
    shot(QStringLiteral("01-main-dark"));

    settings.setTheme(QStringLiteral("light"));
    QTest::qWait(400);
    shot(QStringLiteral("02-main-light"));
    settings.setTheme(QStringLiteral("dark"));
    QTest::qWait(400);

    // context menu + delete confirmation
    auto *groupList = win->findChild<QObject *>("groupList");
    auto *ctxMenu = groupList->findChild<QObject *>("ctxMenu");
    ctxMenu->setProperty("targetIdentify", library.model()->recordings().first().identify);
    QMetaObject::invokeMethod(ctxMenu, "popup");
    QTest::qWait(400);
    shot(QStringLiteral("03-context-menu"));
    auto *menuItem = ctxMenu->findChild<QObject *>("deleteMenuItem");
    QMetaObject::invokeMethod(menuItem, "triggered");
    QTest::qWait(500);
    shot(QStringLiteral("04-delete-confirm"));
    auto *confirmDlg = groupList->findChild<QObject *>("confirmDlg");
    QMetaObject::invokeMethod(confirmDlg, "close");
    QMetaObject::invokeMethod(ctxMenu, "close");
    QTest::qWait(300);

    // export dialog with marks
    playback.setIn(500);
    playback.setOut(2200);
    auto *exportBtn = win->findChild<QObject *>("exportBtn");
    QMetaObject::invokeMethod(exportBtn, "clicked");
    QTest::qWait(600);
    shot(QStringLiteral("05-export-dialog"));
    auto *exportDlg = win->findChild<QObject *>("exportDlg");
    auto *dirEdit = exportDlg->findChild<QObject *>("exportDirEdit");
    auto *nameEdit = exportDlg->findChild<QObject *>("exportNameEdit");
    dirEdit->setProperty("text", demo.path());
    nameEdit->setProperty("text", QStringLiteral("demo_clip.mp4"));
    QMetaObject::invokeMethod(exportDlg, "accept");
    for (int i = 0; i < 60 && exporter.busy(); ++i) QTest::qWait(250);
    QTest::qWait(600);

    // task drawer with history
    auto *tasksBtn = win->findChild<QObject *>("tasksBtn");
    QMetaObject::invokeMethod(tasksBtn, "clicked");
    QTest::qWait(600);
    shot(QStringLiteral("06-tasks"));

    qInfo("SCREENSHOTS DONE: %d recordings, %d tasks", library.model()->rowCount(), tasks.rowCount());
    return 0;
}