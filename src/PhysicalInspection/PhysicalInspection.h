#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class PortInspection : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("ports"); }
    QString title() const override { return I18n::t("USB and other ports"); }
    QString shortDescription() const override
    {
        return I18n::t("Step-by-step USB, HDMI, audio, and other ports with per-port marks.");
    }
    QString category() const override { return I18n::t("Chassis"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Interactive; }
    bool isDemonstration() const override { return false; }
    bool hasInteractivePanel() const override { return true; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

class PhysicalInspection : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("chassis"); }
    QString title() const override { return I18n::t("Chassis and physical condition"); }
    QString shortDescription() const override
    {
        return I18n::t("Hinges, lid, fasteners, impact marks, and other external defects.");
    }
    QString category() const override { return I18n::t("Chassis"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Manual; }
    bool isDemonstration() const override { return false; }
    bool hasInteractivePanel() const override { return true; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
