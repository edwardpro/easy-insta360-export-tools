#include "AppSettings.h"
#include <QStandardPaths>

namespace core {

AppSettings::AppSettings(QObject *parent)
    : QObject(parent), m_s(QStringLiteral("xInstaEasyExport"), QStringLiteral("app")) {}

QString AppSettings::theme() const { return m_s.value(QStringLiteral("theme"), QStringLiteral("system")).toString(); }
void AppSettings::setTheme(const QString &v) { m_s.setValue(QStringLiteral("theme"), v); emit changed(); }

QString AppSettings::language() const { return m_s.value(QStringLiteral("language"), QStringLiteral("system")).toString(); }
void AppSettings::setLanguage(const QString &v) { m_s.setValue(QStringLiteral("language"), v); emit changed(); }

int AppSettings::gapThresholdSec() const { return m_s.value(QStringLiteral("gapThresholdSec"), 180).toInt(); }
void AppSettings::setGapThresholdSec(int v) { m_s.setValue(QStringLiteral("gapThresholdSec"), v); emit changed(); }

bool AppSettings::muteFast() const { return m_s.value(QStringLiteral("muteFast"), true).toBool(); }
void AppSettings::setMuteFast(bool v) { m_s.setValue(QStringLiteral("muteFast"), v); emit changed(); }

QString AppSettings::lastExportDir() const {
    return m_s.value(QStringLiteral("lastExportDir"),
                     QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)).toString();
}
void AppSettings::setLastExportDir(const QString &v) { m_s.setValue(QStringLiteral("lastExportDir"), v); emit changed(); }

} // namespace core