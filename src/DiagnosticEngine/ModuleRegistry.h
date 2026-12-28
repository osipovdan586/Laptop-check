#pragma once

#include "DiagnosticEngine/IDiagnosticModule.h"

#include <memory>
#include <vector>

namespace lc {

class ModuleRegistry {
public:
    ModuleRegistry();

    const std::vector<std::unique_ptr<IDiagnosticModule>> &modules() const { return m_modules; }
    IDiagnosticModule *find(const QString &id) const;
    QStringList ids() const;

private:
    std::vector<std::unique_ptr<IDiagnosticModule>> m_modules;
};

} // namespace lc
