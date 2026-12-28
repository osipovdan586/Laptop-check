#include "DiagnosticEngine/OverviewModule.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide OverviewModule::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("General information");
    guide.whatBody = I18n::t(
        "First identify which laptop you have: manufacturer, model, and OS. That is the basis for comparing with the listing.");
    guide.whyBody = I18n::t(
        "Sometimes a different configuration or variant is sold. Matching the model helps you avoid buying the wrong device.");
    guide.howSteps = {
        I18n::t("Click \"Collect readings automatically\"."),
        I18n::t("Compare manufacturer and model with the chassis label and the listing."),
        I18n::t("If there is a serial number, write it down. Do not share it unnecessarily."),
        I18n::t("Confirm Windows boots without errors."),
        I18n::t("Do not assume the laptop is new just because the system shows specifications.")
    };
    guide.criteria = {
        {I18n::t("Model identified and matches the listing"), I18n::t("Good specification cross-check."), HealthStatus::Good},
        {I18n::t("Model only partly identified"), I18n::t("Compare the label and BIOS manually."), HealthStatus::Attention},
        {I18n::t("Model does not match the listing"), I18n::t("Serious reason to stop the purchase until explained."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t("Specifications describe the device but do not prove it is new or never repaired.");
    guide.limitations = I18n::t("Some vendors store internal model names in the system. Compare them with the label.");
    guide.autoCollectHint = I18n::t("Manufacturer, model, OS, and basic details will be read.");
    guide.manualHint = I18n::t("If the listing shows a different model, note it.");
    return guide;
}

DiagnosticSnapshot OverviewModule::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot OverviewModule::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;

    auto add = [&](const QString &key, const QString &label, const QString &value) {
        if (value.isEmpty()) {
            snapshot.metrics << missingMetric(key, label, I18n::t("No data"));
        } else {
            snapshot.metrics << metric(key, label, value);
        }
    };

    add(QStringLiteral("manufacturer"), I18n::t("Manufacturer"), hardware.manufacturer);
    add(QStringLiteral("model"), I18n::t("Model"), hardware.model);
    add(QStringLiteral("serial"), I18n::t("Serial number"), hardware.serialNumber);
    add(QStringLiteral("os"), I18n::t("OS"), hardware.osName);
    add(QStringLiteral("cpu"), I18n::t("CPU"), hardware.cpuName);
    if (hardware.ramBytes > 0) {
        snapshot.metrics << metric(QStringLiteral("ram"), I18n::t("Memory"), formatBytes(hardware.ramBytes));
    }

    snapshot.automaticSucceeded = !hardware.model.isEmpty() || !hardware.manufacturer.isEmpty();
    snapshot.automaticMessage = snapshot.automaticSucceeded
        ? I18n::t("System information received. Compare it with the chassis and listing.")
        : I18n::t("Could not identify the model. Check the label on the chassis.");
    return snapshot;
}

DiagnosticResult OverviewModule::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto model = findMetric(snapshot, QStringLiteral("model"));
    if (!model || !model->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("Model not identified"),
                          I18n::t("Without a model it is harder to match the laptop to the listing."),
                          snapshot);
    }

    const QString notes = (snapshot.manualSummary + snapshot.userNotes).toLower();
    if (notes.contains(QStringLiteral("mismatch")) || notes.contains(QStringLiteral("не совпад"))) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Model does not match the listing"),
                          I18n::t("You noted a discrepancy. Do not continue the purchase until the seller explains it."),
                          snapshot);
    }

    auto result = makeResult(HealthStatus::Attention,
                             I18n::t("System information received"),
                             I18n::t("Model: %1. This identifies the device, not proof of good health. "
                                     "Compare it with the label and listing.")
                                 .arg(model->value),
                             snapshot);
    result.recommendations << I18n::t("Do not call the laptop new based only on this data.");
    return result;
}

DiagnosticGuide BiosModule::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("BIOS and system information");
    guide.whatBody = I18n::t(
        "BIOS/UEFI starts the laptop before Windows. Model, serial number, and firmware date are usually visible there.");
    guide.whyBody = I18n::t(
        "Matching the serial number with the chassis helps confirm this system belongs to this machine. "
        "A BIOS password can block further setup.");
    guide.howSteps = {
        I18n::t("Collect BIOS information automatically."),
        I18n::t("Reboot and enter BIOS (often F2, Del, Esc, or F10 — depends on the vendor)."),
        I18n::t("Compare model and serial number with the label."),
        I18n::t("Check for a BIOS or drive password."),
        I18n::t("Do not change BIOS settings unless necessary."),
        I18n::t("Exit without saving if you changed nothing.")
    };
    guide.criteria = {
        {I18n::t("BIOS opens and data matches"), I18n::t("Good cross-check."), HealthStatus::Good},
        {I18n::t("Could not enter BIOS"), I18n::t("Confirm the hotkey or whether a password is set."), HealthStatus::Attention},
        {I18n::t("Unknown password set"), I18n::t("Problem for the buyer: the device may be restricted."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t("BIOS date does not prove laptop age; firmware may have been updated.");
    guide.limitations = I18n::t("The app reads only what Windows already exposes. Entering BIOS is manual.");
    guide.autoCollectHint = I18n::t("BIOS vendor, version, and serial number are read if the system provides them.");
    guide.manualHint = I18n::t("Note whether BIOS opened and serial numbers matched.");
    return guide;
}

DiagnosticSnapshot BiosModule::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot BiosModule::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Mixed;

    auto add = [&](const QString &key, const QString &label, const QString &value) {
        if (value.isEmpty()) {
            snapshot.metrics << missingMetric(key, label, I18n::t("No data"));
        } else {
            snapshot.metrics << metric(key, label, value);
        }
    };

    add(QStringLiteral("biosVendor"), I18n::t("BIOS manufacturer"), hardware.biosVendor);
    add(QStringLiteral("biosVersion"), I18n::t("BIOS version"), hardware.biosVersion);
    add(QStringLiteral("biosDate"), I18n::t("BIOS date"), hardware.biosDate);
    add(QStringLiteral("boardManufacturer"), I18n::t("Board manufacturer"), hardware.boardManufacturer);
    add(QStringLiteral("boardProduct"), I18n::t("Board model"), hardware.boardProduct);
    add(QStringLiteral("serial"), I18n::t("Serial number"), hardware.serialNumber);
    add(QStringLiteral("sku"), QStringLiteral("SKU"), hardware.sku);

    snapshot.automaticSucceeded = !hardware.biosVersion.isEmpty() || !hardware.biosVendor.isEmpty();
    snapshot.automaticMessage = I18n::t("BIOS details read from Windows. Entering the BIOS menu must be done manually.");
    return snapshot;
}

DiagnosticResult BiosModule::analyze(const DiagnosticSnapshot &snapshot) const
{
    const QString notes = (snapshot.manualSummary + snapshot.userNotes).toLower();
    if (notes.contains(QStringLiteral("password")) || notes.contains(QStringLiteral("парол"))) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("BIOS or disk password detected"),
                          I18n::t("An unknown password limits how you can use the laptop."),
                          snapshot);
    }

    const auto version = findMetric(snapshot, QStringLiteral("biosVersion"));
    if (!version || !version->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("BIOS version not identified"),
                          I18n::t("Insufficient system data. Check BIOS manually."),
                          snapshot);
    }

    return makeResult(HealthStatus::Attention,
                      I18n::t("BIOS information received"),
                      I18n::t("Version: %1. For a full check, enter BIOS and match the serial on the chassis.")
                          .arg(version->value),
                      snapshot);
}

DiagnosticGuide CoolingModule::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Cooling system");
    guide.whatBody = I18n::t(
        "Fans and heatsinks move heat away from the CPU and GPU. Dust and wear cause noise, throttling, and shutdowns.");
    guide.whyBody = I18n::t(
        "Overheating shortens lifespan and cuts performance. Before buying, listen to the fans and feel chassis heat.");
    guide.howSteps = {
        I18n::t("Power on and listen at idle: light fan noise is OK, grinding is not."),
        I18n::t("Check whether vents look dusty."),
        I18n::t("Use a hard surface without blocking vents."),
        I18n::t("Open a few apps and a browser. The chassis may get warm but should not be painfully hot."),
        I18n::t("Do not block airflow or run a long stress test on your lap."),
        I18n::t("Stop immediately if you smell burning, see heavy throttling, or the machine shuts down."),
        I18n::t("Write down what you notice. Report temperature only from a trusted sensor reading.")
    };
    guide.criteria = {
        {I18n::t("No grinding, vents reasonably clean, chassis not burning hot"), I18n::t("Good practical inspection."), HealthStatus::Good},
        {I18n::t("Loud fans or hot chassis"), I18n::t("Needs attention: possible dust or weak cooling."), HealthStatus::Attention},
        {I18n::t("Shutdowns, burning smell, fan not spinning"), I18n::t("Cooling problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "Temperature is shown only if Windows exposed an ACPI thermal zone. "
        "Missing numbers are not filled with invented degrees.");
    guide.limitations = I18n::t("Not every laptop exposes all sensors. A load stress test is not run.");
    guide.autoCollectHint = I18n::t("Available ACPI temperatures are read if the driver provides them.");
    guide.manualHint = I18n::t("Describe fan noise, heat, and vent condition.");
    return guide;
}

DiagnosticSnapshot CoolingModule::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot CoolingModule::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Mixed;

    if (hardware.cpuTemperatureC) {
        snapshot.metrics << metric(QStringLiteral("cpuTemp"),
                                   I18n::t("ACPI temperature"),
                                   QString::number(*hardware.cpuTemperatureC, 'f', 1),
                                   QStringLiteral("°C"),
                                   QStringLiteral("ROOT\\WMI MSAcpi_ThermalZoneTemperature.CurrentTemperature"));
        snapshot.automaticSucceeded = true;
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("cpuTemp"),
                                          I18n::t("ACPI temperature"),
                                          I18n::t("Sensor unavailable"));
    }
    int index = 1;
    for (const ThermalZoneSnapshot &zone : hardware.thermals) {
        if (!zone.temperatureC) {
            continue;
        }
        snapshot.metrics << metric(QStringLiteral("zone%1").arg(index),
                                   zone.name.isEmpty() ? I18n::t("Zone %1").arg(index) : zone.name,
                                   QString::number(*zone.temperatureC, 'f', 1),
                                   QStringLiteral("°C"));
        snapshot.automaticSucceeded = true;
        ++index;
    }
    if (hardware.cpuLoadPercent) {
        snapshot.metrics << metric(QStringLiteral("load"),
                                   I18n::t("CPU load at check time"),
                                   QString::number(*hardware.cpuLoadPercent),
                                   QStringLiteral("%"));
    }
    if (hardware.cpuCurrentMhz && hardware.cpuMaxMhz && *hardware.cpuMaxMhz > 0 && hardware.cpuLoadPercent
        && *hardware.cpuLoadPercent >= 85
        && *hardware.cpuCurrentMhz * 100 / *hardware.cpuMaxMhz < 70) {
        snapshot.metrics << metric(QStringLiteral("throttleHint"),
                                   I18n::t("Frequency limit indicator"),
                                   I18n::t("under high load, frequency is well below the available maximum"));
    }

    snapshot.automaticMessage = snapshot.automaticSucceeded
        ? I18n::t("Only temperatures Windows provided were collected. No stress test was run.")
        : I18n::t("This model did not expose thermal sensors to Windows. Degrees were not invented.");
    return snapshot;
}

DiagnosticResult CoolingModule::analyze(const DiagnosticSnapshot &snapshot) const
{
    const QString notes = (snapshot.manualSummary + snapshot.userNotes).toLower();
    if (notes.contains(QStringLiteral("burn")) || notes.contains(QStringLiteral("гари"))
        || notes.contains(QStringLiteral("grind")) || notes.contains(QStringLiteral("скрежет"))
        || notes.contains(QStringLiteral("not spin")) || notes.contains(QStringLiteral("не крут"))) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Signs of a cooling problem"),
                          I18n::t("Your notes mention burning smell, grinding, or a fan that does not spin."),
                          snapshot);
    }

    const auto temp = findMetric(snapshot, QStringLiteral("cpuTemp"));
    if (temp && temp->available) {
        const double value = temp->value.toDouble();
        if (value >= 95.0) {
            return makeResult(HealthStatus::Problem,
                              I18n::t("ACPI reports a very high temperature"),
                              I18n::t("About %1 °C. Windows sensor data, not a stress test.")
                                  .arg(value, 0, 'f', 1),
                              snapshot);
        }
        if (value >= 85.0) {
            return makeResult(HealthStatus::Attention,
                              I18n::t("Elevated ACPI temperature"),
                              I18n::t("About %1 °C at check time. Depends on load and ambient temperature.")
                                  .arg(value, 0, 'f', 1),
                              snapshot);
        }
        auto result = makeResult(HealthStatus::Good,
                                 I18n::t("Available temperature in normal range"),
                                 I18n::t("ACPI: %1 °C. Not a complete map of every laptop sensor.")
                                     .arg(value, 0, 'f', 1),
                                 snapshot);
        result.recommendations << I18n::t("Listen to the fans and keep vents clear.");
        return result;
    }

    if (!notes.trimmed().isEmpty()) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("Manual cooling observations recorded"),
                          I18n::t("Sensors unavailable; your notes were saved."),
                          snapshot);
    }

    return makeResult(HealthStatus::ManualCheckRequired,
                      I18n::t("Temperatures unavailable — assess heat manually"),
                      I18n::t("Windows did not expose an ACPI thermal zone. Cooling cannot be assumed OK just because "
                              "the laptop powers on. Listen to the fans and assess chassis heat in manual checks."),
                      snapshot);
}

} // namespace lc