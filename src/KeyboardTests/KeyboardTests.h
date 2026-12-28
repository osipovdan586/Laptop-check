#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class KeyboardTests : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("keyboard"); }
    QString title() const override { return I18n::t("Keyboard"); }
    QString shortDescription() const override
    {
        return I18n::t("Interactive key check: presses highlight on the on-screen keyboard.");
    }
    QString category() const override { return I18n::t("Display and input"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Interactive; }
    bool isDemonstration() const override { return false; }
    bool hasInteractivePanel() const override { return true; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

class TouchpadModule : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("touchpad"); }
    QString title() const override { return I18n::t("Touchpad"); }
    QString shortDescription() const override
    {
        return I18n::t("Cursor movement, clicks, gestures, and press zones.");
    }
    QString category() const override { return I18n::t("Display and input"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Interactive; }
    bool isDemonstration() const override { return false; }
    bool hasInteractivePanel() const override { return true; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
