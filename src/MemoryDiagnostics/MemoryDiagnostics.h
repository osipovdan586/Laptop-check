#pragma once

#include "DiagnosticEngine/GuidedModule.h"
#include "i18n/I18n.h"

namespace lc {

class MemoryDiagnostics : public GuidedModule {
public:
    QString id() const override { return QStringLiteral("ram"); }
    QString title() const override { return I18n::t("System memory (RAM)"); }
    QString shortDescription() const override
    {
        return I18n::t("Capacity, usage, modules, and Windows Memory Diagnostic result if present.");
    }
    QString category() const override { return I18n::t("Performance"); }
    DiagnosticGuide guide() const override;
    CollectionMode preferredMode() const override { return CollectionMode::Mixed; }
    bool isDemonstration() const override { return false; }

    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;
};

} // namespace lc
