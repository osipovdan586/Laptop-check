#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class DisplayTests : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("display"); }
    QString title() const override { return I18n::t("Display"); }
    QString shortDescription() const override
    {
        return I18n::t("Dead pixels, backlight bleed, uniformity, and color fill tests.");
    }
    QString category() const override { return I18n::t("Display and input"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Interactive; }
    bool isDemonstration() const override { return false; }
    bool hasInteractivePanel() const override { return true; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
