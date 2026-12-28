#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"
#include "HardwareInfo/HardwareInfo.h"

namespace lc {

class BatteryDiagnostics : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("battery"); }
    QString title() const override { return I18n::t("Battery"); }
    QString shortDescription() const override
    {
        return I18n::t("Capacity, wear, and battery behavior on AC and battery power.");
    }
    QString category() const override { return I18n::t("Power"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Mixed; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
