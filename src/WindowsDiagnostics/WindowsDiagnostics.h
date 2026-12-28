#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class WindowsDiagnostics : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("windows"); }
    QString title() const override { return I18n::t("Windows and crashes"); }
    QString shortDescription() const override
    {
        return I18n::t("OS version, devices with errors, and critical log events.");
    }
    QString category() const override { return I18n::t("System"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Automatic; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
