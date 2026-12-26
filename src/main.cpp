// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/AppSettings.h"
#include "core/LibraryController.h"
#include "core/TaskManager.h"
#include "playback/PlaybackController.h"
#include "export/ExportEngine.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTranslator>
#include <QLocale>
#include <QLibraryInfo>
#include <QQuickStyle>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDateTime>

static void messageHandler(QtMsgType type, const QMessageLogContext &, const QString &msg) {
    static QFile logFile;
    if (!logFile.isOpen()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                          + QStringLiteral("/logs");
        QDir().mkpath(dir);
        logFile.setFileName(dir + QStringLiteral("/app.log"));
        logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    }
    const QString line = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"))
                       + QLatin1Char(' ') + msg + QLatin1Char('\n');
    if (logFile.isOpen()) { logFile.write(line.toUtf8()); logFile.flush(); }
    fprintf(stderr, "%s", line.toUtf8().constData());
    if (type == QtFatalMsg) abort();
}

static QString resolveLanguage(const QString &pref) {
    const QStringList supported = { QStringLiteral("en"), QStringLiteral("fr"),
                                    QStringLiteral("zh_CN"), QStringLiteral("ja"),
                                    QStringLiteral("zh_TW") };
    QString lang = pref;
    if (lang == QLatin1String("system") || lang.isEmpty()) {
        lang = QLocale::system().name();           // e.g. zh_CN, en_US
        if (lang.startsWith(QLatin1String("zh_HK")) || lang.startsWith(QLatin1String("zh_MO")))
            lang = QStringLiteral("zh_TW");
    }
    if (supported.contains(lang)) return lang;
    const QString base = lang.section(QLatin1Char('_'), 0, 0);
    if (base == QLatin1String("zh")) {
        return lang.contains(QLatin1String("TW")) || lang.contains(QLatin1String("Hant"))
                 ? QStringLiteral("zh_TW") : QStringLiteral("zh_CN");
    }
    if (supported.contains(base)) return base;
    return QStringLiteral("en");
}

int main(int argc, char *argv[]) {
    qInstallMessageHandler(messageHandler);
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("xInstaEasyExport"));
    QApplication::setApplicationName(QStringLiteral("xInstaEasyExport"));
    QApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QQuickStyle::setStyle(QStringLiteral("Mac"));

    core::AppSettings settings;
    core::LibraryController library(&settings);
    playback::PlaybackController playback;
    exportengine::ExportEngine exporter;
    exporter.setLibrary(&library);
    core::TaskManager tasks;
    tasks.setExportEngine(&exporter);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskQueued, &tasks, &core::TaskManager::onExportQueued);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskStarted, &tasks, &core::TaskManager::onExportStarted);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskProgress, &tasks, &core::TaskManager::onExportProgress);
    QObject::connect(&exporter, &exportengine::ExportEngine::taskFinished, &tasks, &core::TaskManager::onExportFinished);
    QObject::connect(&library, &core::LibraryController::deleteStarted, &tasks, &core::TaskManager::onDeleteStarted);
    QObject::connect(&library, &core::LibraryController::deleteFinished, &tasks, &core::TaskManager::onDeleteFinished);
    playback.setMuteFast(settings.muteFast());
    QObject::connect(&settings, &core::AppSettings::changed, [&]() {
        playback.setMuteFast(settings.muteFast());
    });
    QObject::connect(&library, &core::LibraryController::aboutToDelete, &playback,
                     [&playback](const QString &identify) {
        if (playback.loaded() && playback.recording().identify == identify)
            playback.stop();
    });

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(":/styles"));
    // Register as module singletons (context properties are NOT visible inside QML singletons like Theme)
    qmlRegisterSingletonInstance("InstaImport", 1, 0, "Settings", &settings);
    qmlRegisterSingletonInstance("InstaImport", 1, 0, "Library", &library);
    qmlRegisterSingletonInstance("InstaImport", 1, 0, "Playback", &playback);
    qmlRegisterSingletonInstance("InstaImport", 1, 0, "Exporter", &exporter);
    qmlRegisterSingletonInstance("InstaImport", 1, 0, "Tasks", &tasks);

    QTranslator appTrans, qtTrans;
    auto loadTranslators = [&]() {
        const QString lang = resolveLanguage(settings.language());
        QCoreApplication::removeTranslator(&appTrans);
        QCoreApplication::removeTranslator(&qtTrans);
        if (appTrans.load(QStringLiteral(":/i18n/app_%1.qm").arg(lang)))
            QCoreApplication::installTranslator(&appTrans);
        const QString qtDir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
        if (qtTrans.load(QLocale(lang), QStringLiteral("qtbase"), QStringLiteral("_"), qtDir))
            QCoreApplication::installTranslator(&qtTrans);
        engine.retranslate();
    };
    loadTranslators();
    QObject::connect(&settings, &core::AppSettings::changed, &engine, loadTranslators);

    engine.loadFromModule("InstaImport", "Main");
    if (engine.rootObjects().isEmpty()) return -1;
    return app.exec();
}