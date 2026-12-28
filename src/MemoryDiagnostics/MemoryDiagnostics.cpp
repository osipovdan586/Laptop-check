#include "MemoryDiagnostics/MemoryDiagnostics.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {
namespace {

const char *kMemDiagNoErrors = "no errors found";
const char *kMemDiagErrors = "errors found";

} // namespace

DiagnosticGuide MemoryDiagnostics::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("System memory");
    guide.whatBody = I18n::t(
        "RAM holds data for running programs. RAM errors cause freezes and blue screens.");
    guide.whyBody = I18n::t(
        "Compare actual capacity with the listing and check whether the Windows Memory Diagnostic result is in the log.");
    guide.howSteps = {
        I18n::t("Collect capacity, usage, and module list automatically."),
        I18n::t("Compare capacity with the seller's listing."),
        I18n::t("If Windows Memory Diagnostic is in the log, the app will show its outcome."),
        I18n::t("A full error test requires reboot (mdsched.exe) and is not started here.")
    };
    guide.criteria = {
        {I18n::t("Windows Memory Diagnostic: no errors"), I18n::t("A recorded system test with no errors."), HealthStatus::Good},
        {I18n::t("Memory diagnostic found errors"), I18n::t("This is a serious signal."), HealthStatus::Problem},
        {I18n::t("Memory test never run"), I18n::t("Capacity can be compared but errors were not checked."), HealthStatus::InsufficientData}
    };
    guide.criteriaNote = I18n::t(
        "Capacity and module list are configuration, not proof of no errors. "
        "Some memory may be reserved for integrated graphics.");
    guide.limitations = I18n::t(
        "LaptopCheck does not run its own RAM write test. "
        "Only an existing Windows Memory Diagnostic result is used.");
    guide.autoCollectHint = I18n::t("Capacity, available memory, modules, and memory diagnostic log will be read.");
    guide.manualHint = I18n::t("Enter the advertised capacity and any blue screens.");
    return guide;
}

DiagnosticSnapshot MemoryDiagnostics::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot MemoryDiagnostics::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;

    if (hardware.ramBytes > 0) {
        snapshot.metrics << metric(QStringLiteral("total"),
                                   I18n::t("Total"),
                                   formatBytes(hardware.ramBytes),
                                   {},
                                   QStringLiteral("GlobalMemoryStatusEx.ullTotalPhys"));
        snapshot.automaticSucceeded = true;
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("total"), I18n::t("Total"), I18n::t("Could not determine"));
    }
    if (hardware.ramAvailableBytes > 0) {
        snapshot.metrics << metric(QStringLiteral("available"),
                                   I18n::t("Available now"),
                                   formatBytes(hardware.ramAvailableBytes));
    }
    if (hardware.ramUsedBytes > 0) {
        snapshot.metrics << metric(QStringLiteral("used"),
                                   I18n::t("In use now"),
                                   formatBytes(hardware.ramUsedBytes));
    }

    if (!hardware.ramType.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("ramType"),
                                   I18n::t("Memory type"),
                                   hardware.ramType);
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("ramType"),
                                          I18n::t("Memory type"),
                                          I18n::t("SMBIOS did not report"));
    }
    snapshot.metrics << metric(QStringLiteral("modules"),
                               I18n::t("Memory modules"),
                               QString::number(hardware.memoryModules.size()));
    int index = 1;
    for (const MemoryModuleSnapshot &module : hardware.memoryModules) {
        QString value = formatBytes(module.capacityBytes);
        if (module.speedMHz > 0) {
            value += I18n::t(", %1 MHz", QString::number(module.speedMHz));
        }
        if (!module.manufacturer.isEmpty()) {
            value += QStringLiteral(", %1").arg(module.manufacturer);
        }
        if (!module.partNumber.isEmpty()) {
            value += QStringLiteral(" %1").arg(module.partNumber);
        }
        snapshot.metrics << metric(QStringLiteral("module%1").arg(index),
                                   I18n::t("Module %1", QString::number(index)),
                                   value);
        ++index;
    }

    if (hardware.memoryDiagnosticPassed.has_value()) {
        snapshot.metrics << metric(QStringLiteral("memdiag"),
                                   QStringLiteral("Windows Memory Diagnostic"),
                                   *hardware.memoryDiagnosticPassed ? I18n::t(kMemDiagNoErrors)
                                                                    : I18n::t(kMemDiagErrors));
        if (hardware.memoryDiagnosticAt.isValid()) {
            snapshot.metrics << metric(QStringLiteral("memdiagDate"),
                                       I18n::t("Memory test date"),
                                       hardware.memoryDiagnosticAt.toString(QStringLiteral("dd.MM.yyyy")));
        }
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("memdiag"),
                                          QStringLiteral("Windows Memory Diagnostic"),
                                          I18n::t("No result in the log"));
    }

    snapshot.automaticMessage = hardware.memoryDiagnosticPassed.has_value()
        ? I18n::t("A system memory diagnostic result was found.")
        : I18n::t("Memory capacity was read. No Windows Memory Diagnostic result in the log.");
    return snapshot;
}

DiagnosticResult MemoryDiagnostics::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto total = findMetric(snapshot, QStringLiteral("total"));
    if (!total || !total->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("Memory capacity not identified"),
                          I18n::t("Not enough data even to verify configuration."),
                          snapshot);
    }

    const auto diag = findMetric(snapshot, QStringLiteral("memdiag"));
    const QString errorsValue = I18n::t(kMemDiagErrors);
    if (diag && diag->available && diag->value == errorsValue) {
        auto result = makeResult(HealthStatus::Problem,
                                 I18n::t("Windows Memory Diagnostic found errors"),
                                 I18n::t("The system already recorded memory errors. Capacity: %1.", total->value),
                                 snapshot);
        result.recommendations << I18n::t("Memory cannot be considered healthy. Consider refusing the purchase or demanding replacement.");
        return result;
    }
    if (diag && diag->available) {
        auto result = makeResult(HealthStatus::Good,
                                 I18n::t("System memory test found no errors"),
                                 I18n::t("Capacity: %1. An existing Windows Memory Diagnostic result was used, not a made-up test.", total->value),
                                 snapshot);
        result.recommendations << I18n::t("Compare capacity with the listing. A full repeat test still requires reboot.");
        return result;
    }

    auto result = makeResult(HealthStatus::InsufficientData,
                             I18n::t("Capacity read, memory errors not checked"),
                             I18n::t("The system reports %1. There is no Windows Memory Diagnostic in the log. "
                                     "LaptopCheck does not declare memory healthy only because capacity was read.",
                                     total->value),
                             snapshot);
    result.recommendations << I18n::t("Compare capacity with the listing. If possible, request an mdsched.exe test.");
    return result;
}

} // namespace lc