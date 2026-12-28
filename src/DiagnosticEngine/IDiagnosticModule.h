#pragma once

#include "core/Types.h"

#include <QString>

namespace lc {

class IDiagnosticModule {
public:
    virtual ~IDiagnosticModule() = default;

    virtual QString id() const = 0;
    virtual QString title() const = 0;
    virtual QString shortDescription() const = 0;
    virtual QString category() const = 0;
    virtual DiagnosticGuide guide() const = 0;
    virtual CollectionMode preferredMode() const = 0;
    virtual bool isDemonstration() const = 0;
    virtual bool hasInteractivePanel() const { return false; }
    virtual bool supportsAutomaticCollection() const
    {
        return preferredMode() == CollectionMode::Automatic
            || preferredMode() == CollectionMode::Mixed;
    }
    virtual CheckKind checkKind() const
    {
        if (preferredMode() == CollectionMode::Interactive
            || preferredMode() == CollectionMode::Manual) {
            return CheckKind::Manual;
        }
        return CheckKind::Automatic;
    }

    virtual DiagnosticSnapshot collectAutomatic() = 0;
    virtual DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) = 0;
    virtual DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const = 0;
};

} // namespace lc
