#pragma once

#include "core/Types.h"
#include "i18n/I18n.h"

#include <QObject>
#include <QString>
#include <optional>

namespace lc {

class AppSettings : public QObject {
    Q_OBJECT

public:
    explicit AppSettings(QObject *parent = nullptr);

    bool animationsEnabled() const { return m_animationsEnabled; }
    bool confirmExit() const { return m_confirmExit; }
    QString reportsDirectory() const { return m_reportsDirectory; }
    ClaimedSpecs lastClaimedSpecs() const { return m_lastClaimed; }
    std::optional<int> userChargeLimitPercent() const { return m_userChargeLimitPercent; }
    AppLanguage language() const { return m_language; }
    DeviceType deviceType() const { return m_deviceType; }
    bool hasDeviceType() const { return m_deviceType != DeviceType::Unset; }

    void setAnimationsEnabled(bool enabled);
    void setConfirmExit(bool enabled);
    void setReportsDirectory(const QString &path);
    void setLastClaimedSpecs(const ClaimedSpecs &specs);
    void setUserChargeLimitPercent(const std::optional<int> &percent);
    void setLanguage(AppLanguage language);
    void setDeviceType(DeviceType type);

    void load();
    void save() const;

signals:
    void changed();

private:
    bool m_animationsEnabled = true;
    bool m_confirmExit = true;
    QString m_reportsDirectory;
    ClaimedSpecs m_lastClaimed;
    std::optional<int> m_userChargeLimitPercent;
    AppLanguage m_language = AppLanguage::English;
    DeviceType m_deviceType = DeviceType::Unset;
};

} // namespace lc
