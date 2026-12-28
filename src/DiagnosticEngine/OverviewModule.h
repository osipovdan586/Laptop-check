#pragma once

#include "DiagnosticEngine/GuidedModule.h"

#include "i18n/I18n.h"

namespace lc {

class OverviewModule : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("overview"); }
    QString title() const override { return I18n::t("Laptop overview"); }
    QString shortDescription() const override
    {
        return I18n::t("Model, manufacturer, OS, and cross-check with the seller listing.");
    }
    QString category() const override { return I18n::t("System"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Automatic; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

class BiosModule : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("bios"); }
    QString title() const override { return I18n::t("BIOS and system information"); }
    QString shortDescription() const override
    {
        return I18n::t("BIOS version, serial number, and cross-check of system data.");
    }
    QString category() const override { return I18n::t("System"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Mixed; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

class CoolingModule : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("cooling"); }
    QString title() const override { return I18n::t("Cooling system"); }
    QString shortDescription() const override
    {
        return I18n::t("Fan noise, heat, vents, and safe limits for checking.");
    }
    QString category() const override { return I18n::t("Reliability"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Mixed; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc