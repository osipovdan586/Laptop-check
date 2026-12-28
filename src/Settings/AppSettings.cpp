#include "Settings/AppSettings.h"

#include <QDir>
#include <QJsonDocument>
#include <QSettings>
#include <QStandardPaths>

namespace lc {

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
    m_reportsDirectory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
        + QStringLiteral("/LaptopCheck");
    load();
}

void AppSettings::setAnimationsEnabled(bool enabled)
{
    m_animationsEnabled = enabled;
    save();
    emit changed();
}

void AppSettings::setConfirmExit(bool enabled)
{
    m_confirmExit = enabled;
    save();
    emit changed();
}

void AppSettings::setReportsDirectory(const QString &path)
{
    m_reportsDirectory = path;
    save();
    emit changed();
}

void AppSettings::setLastClaimedSpecs(const ClaimedSpecs &specs)
{
    m_lastClaimed = specs;
    save();
    emit changed();
}

void AppSettings::setUserChargeLimitPercent(const std::optional<int> &percent)
{
    if (percent.has_value() && (*percent < 20 || *percent > 100)) {
        m_userChargeLimitPercent.reset();
    } else {
        m_userChargeLimitPercent = percent;
    }
    save();
    emit changed();
}

void AppSettings::setDeviceType(DeviceType type)
{
    if (m_deviceType == type) {
        return;
    }
    m_deviceType = type;
    save();
    emit changed();
}

void AppSettings::setLanguage(AppLanguage language)
{
    if (m_language == language) {
        return;
    }
    m_language = language;
    save();
    emit changed();
    I18n::instance().setLanguage(language);
}

void AppSettings::load()
{
    QSettings settings(QStringLiteral("LaptopCheck"), QStringLiteral("LaptopCheck"));
    m_animationsEnabled = settings.value(QStringLiteral("animationsEnabled"), true).toBool();
    m_confirmExit = settings.value(QStringLiteral("confirmExit"), true).toBool();
    m_reportsDirectory = settings.value(QStringLiteral("reportsDirectory"), m_reportsDirectory).toString();
    const QByteArray claimed = settings.value(QStringLiteral("lastClaimedSpecs")).toByteArray();
    if (!claimed.isEmpty()) {
        m_lastClaimed = claimedSpecsFromJson(QJsonDocument::fromJson(claimed).object());
    }
    if (settings.contains(QStringLiteral("userChargeLimitPercent"))) {
        const int limit = settings.value(QStringLiteral("userChargeLimitPercent"), -1).toInt();
        if (limit >= 20 && limit <= 100) {
            m_userChargeLimitPercent = limit;
        }
    }
    m_language = I18n::fromCode(settings.value(QStringLiteral("language"), QStringLiteral("en")).toString());
    m_deviceType = deviceTypeFromCode(settings.value(QStringLiteral("deviceType")).toString());
}

void AppSettings::save() const
{
    QSettings settings(QStringLiteral("LaptopCheck"), QStringLiteral("LaptopCheck"));
    settings.setValue(QStringLiteral("animationsEnabled"), m_animationsEnabled);
    settings.setValue(QStringLiteral("confirmExit"), m_confirmExit);
    settings.setValue(QStringLiteral("reportsDirectory"), m_reportsDirectory);
    settings.setValue(QStringLiteral("lastClaimedSpecs"),
                      QJsonDocument(claimedSpecsToJson(m_lastClaimed)).toJson(QJsonDocument::Compact));
    if (m_userChargeLimitPercent.has_value()) {
        settings.setValue(QStringLiteral("userChargeLimitPercent"), *m_userChargeLimitPercent);
    } else {
        settings.remove(QStringLiteral("userChargeLimitPercent"));
    }
    settings.setValue(QStringLiteral("language"), I18n::toCode(m_language));
    if (m_deviceType == DeviceType::Unset) {
        settings.remove(QStringLiteral("deviceType"));
    } else {
        settings.setValue(QStringLiteral("deviceType"), deviceTypeCode(m_deviceType));
    }
    QDir().mkpath(m_reportsDirectory);
}

} // namespace lc
