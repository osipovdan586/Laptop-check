#pragma once

#include "DiagnosticEngine/IDiagnosticModule.h"

namespace lc {

class GuidedModule : public IDiagnosticModule {
public:
    DiagnosticSnapshot collectAutomatic() override;
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &hardware) override;
    DiagnosticResult analyze(const DiagnosticSnapshot &snapshot) const override;

protected:
    DiagnosticResult makeResult(HealthStatus status,
                                const QString &headline,
                                const QString &summary,
                                const DiagnosticSnapshot &snapshot) const;
    static Metric metric(const QString &key,
                         const QString &label,
                         const QString &value,
                         const QString &unit = {},
                         const QString &source = QStringLiteral("automatic"),
                         bool available = true);
    static Metric missingMetric(const QString &key, const QString &label, const QString &reason);
    static std::optional<Metric> findMetric(const DiagnosticSnapshot &snapshot, const QString &key);
};

} // namespace lc
