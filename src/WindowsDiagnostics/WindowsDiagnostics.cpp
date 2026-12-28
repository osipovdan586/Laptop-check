#include "WindowsDiagnostics/WindowsDiagnostics.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide WindowsDiagnostics::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Windows health");
    guide.whatBody = I18n::t(
        "The system log keeps blue screens, unexpected shutdowns, and device errors — traces the seller may omit.");
    guide.whyBody = I18n::t(
        "Repeated Kernel-Power 41, Event 6008, and bugcheck events suggest instability.");
    guide.howSteps = {
        I18n::t("Collect Windows version and device errors automatically."),
        I18n::t("The app reads existing events only; it fixes nothing.")
    };
    guide.criteria = {
        {I18n::t("No devices with errors and no cluster of critical crashes"), I18n::t("Log shows no obvious instability."), HealthStatus::Good},
        {I18n::t("Devices with error codes"), I18n::t("Check Device Manager."), HealthStatus::Attention},
        {I18n::t("Several unexpected shutdowns or bugcheck"), I18n::t("Serious signal."), HealthStatus::Problem}
    };
    guide.limitations = I18n::t(
        "The log may have been cleared. Missing events do not prove there were never crashes.");
    guide.autoCollectHint = I18n::t("Windows version, PnP errors, and events 41/6008/1001 will be read.");
    guide.manualHint = I18n::t("Note whether you saw a blue screen during inspection.");
    return guide;
}

DiagnosticSnapshot WindowsDiagnostics::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot WindowsDiagnostics::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;
    snapshot.metrics << metric(QStringLiteral("os"), I18n::t("Operating system"), hardware.osName,
                               {}, QStringLiteral("Win32_OperatingSystem / registry"));
    snapshot.metrics << metric(QStringLiteral("kernel"), I18n::t("Kernel"), hardware.osVersion,
                               {}, QStringLiteral("Win32_OperatingSystem.Version"));
    snapshot.metrics << metric(QStringLiteral("arch"), I18n::t("Architecture"), hardware.osArchitecture,
                               {}, QStringLiteral("Win32_OperatingSystem.OSArchitecture"));
    snapshot.metrics << metric(QStringLiteral("pnp"),
                               I18n::t("Devices with errors"),
                               QString::number(hardware.pnpErrors.size()),
                               {},
                               QStringLiteral("Win32_PnPEntity ConfigManagerErrorCode != 0 (except 28/45)"));
    snapshot.metrics << metric(QStringLiteral("shutdowns"),
                               I18n::t("Unexpected shutdown/bugcheck events"),
                               QString::number(hardware.unexpectedShutdowns),
                               {},
                               QStringLiteral("wevtutil System EventID 41/6008/1001"));
    int index = 1;
    for (const PnpErrorSnapshot &error : hardware.pnpErrors) {
        snapshot.metrics << metric(QStringLiteral("pnp%1").arg(index),
                                   I18n::t("Device error %1", QString::number(index)),
                                   I18n::t("%1 — code %2")
                                       .arg(error.name, QString::number(error.configErrorCode)));
        ++index;
    }
    index = 1;
    for (const QString &event : hardware.recentCriticalEvents) {
        snapshot.metrics << metric(QStringLiteral("evt%1").arg(index),
                                   I18n::t("Log event %1", QString::number(index)),
                                   event);
        if (++index > 6) {
            break;
        }
    }
    snapshot.automaticSucceeded = !hardware.osName.isEmpty();
    snapshot.automaticMessage = I18n::t(
        "Existing system information was read. The log may have been cleared; no new stability tests were run.");
    return snapshot;
}

DiagnosticResult WindowsDiagnostics::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto os = findMetric(snapshot, QStringLiteral("os"));
    if (!os || !os->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("Windows version not identified"),
                          I18n::t("Without OS version you cannot match the listing and log."),
                          snapshot);
    }
    const int shutdowns = findMetric(snapshot, QStringLiteral("shutdowns"))
        ? findMetric(snapshot, QStringLiteral("shutdowns"))->value.toInt()
        : 0;
    const int pnp = findMetric(snapshot, QStringLiteral("pnp"))
        ? findMetric(snapshot, QStringLiteral("pnp"))->value.toInt()
        : 0;
    if (shutdowns >= 3) {
        auto result = makeResult(HealthStatus::Problem,
                                 I18n::t("Repeated critical crashes in the log"),
                                 I18n::t("Events 41/6008/1001 found: %1. Not proof of current failure, but a serious instability trace.",
                                         QString::number(shutdowns)),
                                 snapshot);
        result.recommendations << I18n::t("Ask to see the laptop after sleep, load, and several reboots.");
        return result;
    }
    if (pnp > 0 || shutdowns > 0) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("System remarks present"),
                          I18n::t("Devices with errors: %1, critical events: %2. Investigate the cause.",
                                  QString::number(pnp),
                                  QString::number(shutdowns)),
                          snapshot);
    }
    auto result = makeResult(HealthStatus::Good,
                             I18n::t("No current critical traces in the system"),
                             I18n::t("%1. No devices with errors; no bugcheck cluster in the sample. The log may have been cleared.",
                                     os->value),
                             snapshot);
    result.recommendations << I18n::t("This is not a Windows load test.");
    return result;
}

} // namespace lc