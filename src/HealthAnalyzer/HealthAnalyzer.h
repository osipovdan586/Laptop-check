#pragma once

#include "DiagnosticEngine/IDiagnosticModule.h"
#include "core/Types.h"

#include <vector>
#include <memory>

namespace lc {

class DiagnosticSession;

class HealthAnalyzer {
public:
    OverallAssessment analyze(const DiagnosticSession &session,
                              const std::vector<std::unique_ptr<IDiagnosticModule>> &modules,
                              DeviceType deviceType = DeviceType::Unset,
                              const HardwareSnapshot &hardware = {}) const;
};

} // namespace lc
