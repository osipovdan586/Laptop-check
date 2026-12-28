#include "NetworkDiagnostics/NetworkDiagnostics.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide NetworkDiagnostics::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Network adapters");
    guide.whatBody = I18n::t(
        "Wi-Fi and Ethernet let you use the device live and see whether Windows sees network hardware.");
    guide.whyBody = I18n::t(
        "Missing Wi-Fi or a driver error is a common reason to negotiate or walk away.");
    guide.howSteps = {
        I18n::t("Collect the adapter list automatically."),
        I18n::t("Compare Wi-Fi and Ethernet presence with the listing."),
        I18n::t("The app does not ping the internet or change network settings.")
    };
    guide.criteria = {
        {I18n::t("Adapters present, error code 0"), I18n::t("Windows considers devices working. Internet was not pinged."), HealthStatus::Good},
        {I18n::t("Adapter found, status unknown"), I18n::t("Identified without state."), HealthStatus::InsufficientData},
        {I18n::t("Device error code ≠ 0"), I18n::t("Driver or hardware problem."), HealthStatus::Problem}
    };
    guide.limitations = I18n::t(
        "Adapter presence does not prove stable Wi-Fi on a real network. Link speed is not measured.");
    guide.autoCollectHint = I18n::t("Physical Windows network adapters will be read.");
    guide.manualHint = I18n::t("Note whether Wi-Fi picks up the seller's network.");
    return guide;
}

DiagnosticSnapshot NetworkDiagnostics::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot NetworkDiagnostics::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;

    if (hardware.networks.isEmpty()) {
        snapshot.metrics << missingMetric(QStringLiteral("count"),
                                          I18n::t("Network adapters"),
                                          I18n::t("Not found"));
        snapshot.automaticSucceeded = false;
        snapshot.automaticMessage = I18n::t("Windows did not return physical network adapters.");
        return snapshot;
    }

    snapshot.automaticSucceeded = true;
    bool wifi = false;
    bool ethernet = false;
    bool anyError = false;
    int index = 1;
    const QString yes = I18n::t("yes");
    const QString no = I18n::t("no");
    const QString present = I18n::t("present");
    const QString notFound = I18n::t("not found");
    for (const NetworkAdapterSnapshot &adapter : hardware.networks) {
        if (adapter.adapterKind == QStringLiteral("Wi-Fi")) {
            wifi = true;
        }
        if (adapter.adapterKind == QStringLiteral("Ethernet")) {
            ethernet = true;
        }
        if (adapter.configErrorCode.value_or(0) != 0) {
            anyError = true;
        }
        snapshot.metrics << metric(QStringLiteral("net%1").arg(index),
                                   I18n::t("Adapter %1", QString::number(index)),
                                   QStringLiteral("%1 (%2), %3")
                                       .arg(adapter.name,
                                            adapter.adapterKind.isEmpty() ? I18n::t("network") : adapter.adapterKind,
                                            adapter.connectionText),
                                   {},
                                   QStringLiteral("Win32_NetworkAdapter"));
        if (adapter.configErrorCode) {
            snapshot.metrics << metric(QStringLiteral("net%1err").arg(index),
                                       I18n::t("Adapter %1: device code", QString::number(index)),
                                       QString::number(*adapter.configErrorCode),
                                       {},
                                       QStringLiteral("Win32_NetworkAdapter.ConfigManagerErrorCode"));
        }
        ++index;
    }
    snapshot.metrics << metric(QStringLiteral("wifi"), I18n::t("Wi-Fi adapter"), wifi ? present : notFound);
    snapshot.metrics << metric(QStringLiteral("ethernet"), I18n::t("Ethernet adapter"), ethernet ? present : notFound);
    snapshot.metrics << metric(QStringLiteral("anyError"), I18n::t("Device error"), anyError ? yes : no);
    snapshot.automaticMessage = I18n::t("Adapter list collected. Internet speed was not measured.");
    return snapshot;
}

DiagnosticResult NetworkDiagnostics::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto count = findMetric(snapshot, QStringLiteral("net1"));
    if (!count || !count->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("Network adapters not identified"),
                          I18n::t("Wi-Fi or Ethernet cannot be confirmed from missing data alone."),
                          snapshot);
    }
    const auto anyError = findMetric(snapshot, QStringLiteral("anyError"));
    if (anyError && anyError->value == I18n::t("yes")) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Network device error"),
                          I18n::t("Device Manager reports an error code. This is not a signal strength test."),
                          snapshot);
    }
    auto result = makeResult(HealthStatus::Good,
                             I18n::t("Network adapters without device error"),
                             I18n::t("Windows sees adapters with no Device Manager error code. "
                                     "This is device state, not Wi-Fi quality or internet speed."),
                             snapshot);
    result.recommendations << I18n::t("If needed, open a web page at the seller's. No ping is not a fault.");
    return result;
}

} // namespace lc