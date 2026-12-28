#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class NetworkDiagnostics : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("network"); }
    QString title() const override { return I18n::t("Network"); }
    QString shortDescription() const override
    {
        return I18n::t("Wi-Fi and Ethernet adapters, drivers, and device errors.");
    }
    QString category() const override { return I18n::t("Connectivity"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Automatic; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
