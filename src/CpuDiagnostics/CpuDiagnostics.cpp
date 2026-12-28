#include "CpuDiagnostics/CpuDiagnostics.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide CpuDiagnostics::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Processor");
    guide.whatBody = I18n::t(
        "The processor runs computations. It affects system speed, heat, and stability under load.");
    guide.whyBody = I18n::t(
        "Before buying, confirm the advertised model is installed, the system sees the cores, and Windows does not report a device error. "
        "The processor name alone does not prove it is healthy under load.");
    guide.howSteps = {
        I18n::t("Press \"Start check\" or collect metrics automatically in this section."),
        I18n::t("Compare model, core count, and thread count with the listing."),
        I18n::t("Current frequency at idle is usually below maximum — normal power saving, not a fault."),
        I18n::t("If Windows reports a processor device error, resolve it before buying."),
        I18n::t("LaptopCheck does not run a stress test: it can be risky on someone else's laptop.")
    };
    guide.criteria = {
        {I18n::t("Windows Status OK and device error code 0"), I18n::t("The system considers the processor working. This is not a load test."), HealthStatus::Good},
        {I18n::t("Model and frequencies read, device status unknown"), I18n::t("Identified but device state is insufficient."), HealthStatus::InsufficientData},
        {I18n::t("Status Error/Degraded or ConfigManagerErrorCode ≠ 0"), I18n::t("Windows reports a device problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "Current frequency vs base/max is for reference only. "
        "Low frequency at idle is not a fault.");
    guide.limitations = I18n::t(
        "Temperature and stability under load are not measured here. "
        "The app does not show invented temperatures or run a stress test.");
    guide.autoCollectHint = I18n::t("Model, cores, threads, frequencies, and Windows device status will be read.");
    guide.manualHint = I18n::t("Note whether the model matches the listing and whether there were shutdowns.");
    return guide;
}

DiagnosticSnapshot CpuDiagnostics::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot CpuDiagnostics::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;

    if (!hardware.cpuName.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("name"), I18n::t("Model"), hardware.cpuName,
                                   {}, QStringLiteral("Win32_Processor.Name / registry ProcessorNameString"));
        snapshot.automaticSucceeded = true;
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("name"), I18n::t("Model"), I18n::t("Could not determine"));
    }
    if (hardware.cpuCores > 0) {
        snapshot.metrics << metric(QStringLiteral("cores"), I18n::t("Cores"), QString::number(hardware.cpuCores),
                                   {}, QStringLiteral("Win32_Processor.NumberOfCores"));
    }
    if (hardware.cpuLogicalProcessors > 0) {
        snapshot.metrics << metric(QStringLiteral("threads"),
                                   I18n::t("Threads"),
                                   QString::number(hardware.cpuLogicalProcessors),
                                   {},
                                   QStringLiteral("Win32_Processor.NumberOfLogicalProcessors / GetNativeSystemInfo"));
    }
    if (hardware.cpuBaseMhz.has_value()) {
        snapshot.metrics << metric(QStringLiteral("baseMhz"),
                                   I18n::t("Base frequency"),
                                   QString::number(*hardware.cpuBaseMhz),
                                   QStringLiteral("MHz"),
                                   QStringLiteral("Win32_Processor.MaxClockSpeed (base, not turbo)"));
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("baseMhz"),
                                          I18n::t("Base frequency"),
                                          I18n::t("Unavailable"));
    }
    if (hardware.cpuCurrentMhz.has_value()) {
        snapshot.metrics << metric(QStringLiteral("currentMhz"),
                                   I18n::t("Current frequency"),
                                   QString::number(*hardware.cpuCurrentMhz),
                                   QStringLiteral("MHz"),
                                   QStringLiteral("CallNtPowerInformation/PROCESSOR_POWER_INFORMATION.CurrentMhz or registry ~MHz"));
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("currentMhz"),
                                          I18n::t("Current frequency"),
                                          I18n::t("Unavailable"));
    }
    if (hardware.cpuMaxMhz.has_value()) {
        snapshot.metrics << metric(QStringLiteral("maxMhz"),
                                   I18n::t("Maximum available frequency"),
                                   QString::number(*hardware.cpuMaxMhz),
                                   QStringLiteral("MHz"),
                                   QStringLiteral("PROCESSOR_POWER_INFORMATION.MaxMhz or Win32_Processor.MaxClockSpeed"));
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("maxMhz"),
                                          I18n::t("Maximum available frequency"),
                                          I18n::t("Unavailable"));
    }
    if (hardware.cpuLoadPercent.has_value()) {
        snapshot.metrics << metric(QStringLiteral("load"),
                                   I18n::t("Load at check time"),
                                   QString::number(*hardware.cpuLoadPercent),
                                   QStringLiteral("%"),
                                   QStringLiteral("Win32_Processor.LoadPercentage"));
    }
    if (!hardware.cpuStatus.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("status"), I18n::t("Windows status"), hardware.cpuStatus,
                                   {}, QStringLiteral("Win32_Processor.Status"));
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("status"), I18n::t("Windows status"), I18n::t("Not reported"));
    }
    if (hardware.cpuConfigErrorCode.has_value()) {
        snapshot.metrics << metric(QStringLiteral("configError"),
                                   I18n::t("Device error code"),
                                   QString::number(*hardware.cpuConfigErrorCode));
    }

    snapshot.automaticMessage = I18n::t("Processor information was read from Windows. No load test was run.");
    return snapshot;
}

DiagnosticResult CpuDiagnostics::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto name = findMetric(snapshot, QStringLiteral("name"));
    if (!name || !name->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("Processor not identified"),
                          I18n::t("Windows did not return a processor model."),
                          snapshot);
    }

    const auto status = findMetric(snapshot, QStringLiteral("status"));
    const auto config = findMetric(snapshot, QStringLiteral("configError"));
    const QString statusText = status && status->available ? status->value : QString();
    const int configCode = (config && config->available) ? config->value.toInt() : 0;

    if (statusText.contains(QStringLiteral("Error"), Qt::CaseInsensitive)
        || statusText.contains(QStringLiteral("Degraded"), Qt::CaseInsensitive)
        || configCode != 0) {
        auto result = makeResult(HealthStatus::Problem,
                                 I18n::t("Windows reports a processor problem"),
                                 I18n::t("Model: %1. Status: %2, device code: %3.")
                                     .arg(name->value,
                                          statusText.isEmpty() ? I18n::t("none") : statusText,
                                          QString::number(configCode)),
                                 snapshot);
        result.recommendations << I18n::t("Check Device Manager before buying.");
        return result;
    }

    if (statusText.compare(QStringLiteral("OK"), Qt::CaseInsensitive) == 0) {
        auto result = makeResult(HealthStatus::Good,
                                 I18n::t("Processor appears working"),
                                 I18n::t("Model: %1. Windows Status = OK, device error code 0. "
                                         "This is device state, not a stress-test result.",
                                         name->value),
                                 snapshot);
        result.recommendations << I18n::t("Compare the model with the listing. Stability under load was not tested separately.");
        return result;
    }

    return makeResult(HealthStatus::InsufficientData,
                      I18n::t("Processor identified, no device status"),
                      I18n::t("Model: %1. Specs were read but Windows did not give a clear Status. "
                              "The processor cannot be declared healthy from the name alone.",
                              name->value),
                      snapshot);
}

} // namespace lc