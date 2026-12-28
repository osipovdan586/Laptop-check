#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class StorageDiagnostics : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("storage"); }
    QString title() const override { return QStringLiteral("SSD/HDD"); }
    QString shortDescription() const override
    {
        return I18n::t("Model, capacity, free space, type, and available Windows SMART/health metrics.");
    }
    QString category() const override { return I18n::t("Storage"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Mixed; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
