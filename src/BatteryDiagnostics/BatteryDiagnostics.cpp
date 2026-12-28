#include "BatteryDiagnostics/BatteryDiagnostics.h"
#include "BatteryDiagnostics/BatteryHealth.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide BatteryDiagnostics::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Laptop battery");
    guide.whatBody = I18n::t(
        "The battery stores energy and lets you work away from an outlet. "
        "Over time Full Charge Capacity decreases relative to Design Capacity — that is wear. "
        "A maximum charge limit (70% or 80%) is set in BIOS or the manufacturer's utility "
        "and is not wear.");
    guide.whyBody = I18n::t(
        "Before buying, separate current charge, charge limit, and estimated wear. "
        "Heavy wear affects battery life. A charge limit is a normal setting to extend service life.");
    guide.howSteps = {
        I18n::t("Connect the charger and confirm the power indicator responds."),
        I18n::t("Press \"Collect metrics automatically\"."),
        I18n::t("Compare Design Capacity and Full Charge Capacity. Wear is calculated only from them."),
        I18n::t("Do not treat 70–80% charge as wear: it may be the charge limit."),
        I18n::t("If Design Capacity and Full Charge Capacity are missing, run powercfg /batteryreport in Windows Terminal."),
        I18n::t("In the HTML report find DESIGN CAPACITY and FULL CHARGE CAPACITY. Cycle Count, if present, is from the report too. Charge limit is not listed there."),
        I18n::t("If the charge limit is known from BIOS or the manufacturer's utility, enter it manually in settings. Such entries are USER_REPORTED.")
    };
    guide.criteria = {
        {I18n::t("Wear 0–20%"), I18n::t("Guide for good condition by capacity. Do not confuse with charge limit."), HealthStatus::Good},
        {I18n::t("Wear 21–50%"), I18n::t("Noticeable wear. This is not battery failure and not caused by charge limit."), HealthStatus::Attention},
        {I18n::t("Wear over 50%"), I18n::t("Heavy wear. Replacement is likely. This is from capacities, not current charge percent."), HealthStatus::Problem},
        {I18n::t("No Design Capacity or Full Charge Capacity"), I18n::t("INSUFFICIENT_DATA. Missing data is not a fault."), HealthStatus::InsufficientData}
    };
    guide.criteriaNote = I18n::t(
        "Battery Wear (%) = (1 − Full Charge Capacity / Design Capacity) × 100. "
        "This is a practical guide, not a factory certificate. "
        "powercfg /batteryreport gives capacities and cycles but not the user-set charge limit.");
    guide.limitations = I18n::t(
        "Windows Battery API and GetSystemPowerStatus do not expose Charge Limit. "
        "WMI and vendor registry work only if the utility actually wrote the value. "
        "The app does not guess the limit from current charge percent. "
        "Full Charge Capacity can fluctuate and be inaccurate. "
        "100% charge does not mean the battery is new.");
    guide.autoCollectHint = I18n::t(
        "The app reads charge, power, Design Capacity, and Full Charge Capacity. "
        "Charge limit is searched in known vendor interfaces and is not inferred from current charge.");
    guide.manualHint = I18n::t(
        "Enter Design Capacity and Full Charge Capacity in mWh from the battery report. "
        "Charge limit can be entered separately — that is USER_REPORTED, not VERIFIED.");
    return guide;
}

DiagnosticSnapshot BatteryDiagnostics::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot BatteryDiagnostics::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;
    const BatterySnapshot &battery = hardware.battery;
    const BatteryHealthAssessment health = assessBatteryHealth(batteryHealthInputFromSnapshot(battery));

    snapshot.metrics << metric(QStringLiteral("present"),
                               I18n::t("Battery detected"),
                               battery.present ? I18n::t("Yes") : I18n::t("No"),
                               {},
                               QStringLiteral("GetSystemPowerStatus.BatteryFlag / Win32_Battery"));

    if (battery.chargePercent.has_value()) {
        snapshot.metrics << metric(QStringLiteral("charge"),
                                   I18n::t("Current charge"),
                                   QString::number(*battery.chargePercent),
                                   QStringLiteral("%"),
                                   QStringLiteral("GetSystemPowerStatus.BatteryLifePercent"));
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("charge"),
                                          I18n::t("Current charge"),
                                          I18n::t("The system did not report charge percent"));
    }

    if (battery.chargeLimitPercent.has_value()) {
        snapshot.metrics << metric(QStringLiteral("chargeLimit"),
                                   I18n::t("Charge limit"),
                                   QString::number(*battery.chargeLimitPercent),
                                   QStringLiteral("%"),
                                   battery.chargeLimitSource.isEmpty()
                                       ? chargeLimitTrustLabel(battery.chargeLimitTrust)
                                       : battery.chargeLimitSource);
        snapshot.metrics << metric(QStringLiteral("chargeLimitTrust"),
                                   I18n::t("Charge limit trust"),
                                   chargeLimitTrustLabel(battery.chargeLimitTrust));
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("chargeLimit"),
                                          I18n::t("Charge limit"),
                                          chargeLimitUnknownMessage());
    }

    if (battery.onAcPower.has_value()) {
        snapshot.metrics << metric(QStringLiteral("ac"),
                                   I18n::t("On AC power"),
                                   *battery.onAcPower ? I18n::t("Yes") : I18n::t("No"),
                                   {},
                                   QStringLiteral("GetSystemPowerStatus.ACLineStatus"));
    }

    if (battery.designCapacityMWh.has_value()) {
        snapshot.metrics << metric(QStringLiteral("design"),
                                   I18n::t("Design capacity"),
                                   QString::number(*battery.designCapacityMWh),
                                   QStringLiteral("mWh"),
                                   battery.designCapacitySource.isEmpty() ? QStringLiteral("automatic")
                                                                          : battery.designCapacitySource);
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("design"),
                                          I18n::t("Design capacity"),
                                          I18n::t("Unavailable via WMI and powercfg"));
    }

    if (battery.fullChargeCapacityMWh.has_value()) {
        snapshot.metrics << metric(QStringLiteral("full"),
                                   I18n::t("Full Charge Capacity"),
                                   QString::number(*battery.fullChargeCapacityMWh),
                                   QStringLiteral("mWh"),
                                   battery.fullChargeCapacitySource.isEmpty() ? QStringLiteral("automatic")
                                                                              : battery.fullChargeCapacitySource);
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("full"),
                                          I18n::t("Full Charge Capacity"),
                                          I18n::t("Unavailable via WMI and powercfg"));
    }

    snapshot.metrics << metric(QStringLiteral("formula"),
                               I18n::t("Wear formula"),
                               QStringLiteral("(1 − Full Charge Capacity / Design Capacity) × 100"),
                               {},
                               QStringLiteral("Battery Wear, not charge percent"));

    if (health.wearPercent.has_value()) {
        snapshot.metrics << metric(QStringLiteral("wear"),
                                   I18n::t("Estimated wear"),
                                   QString::number(*health.wearPercent, 'f', 1),
                                   QStringLiteral("%"),
                                   QStringLiteral("(1 - FullChargeCapacity / DesignCapacity) * 100"));
        snapshot.metrics << metric(QStringLiteral("health"),
                                   I18n::t("Remaining capacity"),
                                   QString::number(health.remainingCapacityPercent.value_or(0.0), 'f', 1),
                                   QStringLiteral("%"),
                                   QStringLiteral("FullChargeCapacity / DesignCapacity * 100"));
    }

    snapshot.metrics << metric(QStringLiteral("healthCode"),
                               I18n::t("Battery condition"),
                               batteryHealthCode(health.status));

    if (battery.cycleCount.has_value()) {
        snapshot.metrics << metric(QStringLiteral("cycles"),
                                   I18n::t("Charge cycles"),
                                   QString::number(*battery.cycleCount),
                                   {},
                                   battery.cycleCountSource.isEmpty() ? QStringLiteral("automatic")
                                                                      : battery.cycleCountSource);
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("cycles"),
                                          I18n::t("Charge cycles"),
                                          I18n::t("Counter is 0 or unavailable — value is not substituted"));
    }

    if (battery.powercfgDesignCapacityMWh) {
        snapshot.metrics << metric(QStringLiteral("powercfgDesign"),
                                   QStringLiteral("powercfg Design Capacity"),
                                   QString::number(*battery.powercfgDesignCapacityMWh),
                                   QStringLiteral("mWh"),
                                   QStringLiteral("powercfg /batteryreport"));
    }
    if (battery.powercfgFullChargeCapacityMWh) {
        snapshot.metrics << metric(QStringLiteral("powercfgFull"),
                                   QStringLiteral("powercfg Full Charge Capacity"),
                                   QString::number(*battery.powercfgFullChargeCapacityMWh),
                                   QStringLiteral("mWh"),
                                   QStringLiteral("powercfg /batteryreport"));
    }
    snapshot.metrics << metric(QStringLiteral("powercfgNotLimit"),
                               I18n::t("powercfg and charge limit"),
                               I18n::t("Battery Report does not contain Charge Limit. "
                                       "DESIGN CAPACITY, FULL CHARGE CAPACITY, and CYCLE COUNT are not the charge limit."),
                               {},
                               QStringLiteral("powercfg /batteryreport"));

    if (!battery.designCapacitySource.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("designSource"),
                                   I18n::t("Design Capacity source"),
                                   battery.designCapacitySource);
    }
    if (!battery.fullChargeCapacitySource.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("fullSource"),
                                   I18n::t("Full Charge Capacity source"),
                                   battery.fullChargeCapacitySource);
    }
    if (!battery.capacitySource.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("source"),
                                   I18n::t("Primary capacity source"),
                                   battery.capacitySource);
    }
    if (battery.designCapacityMWh && battery.powercfgDesignCapacityMWh) {
        const bool match = *battery.designCapacityMWh == *battery.powercfgDesignCapacityMWh;
        snapshot.metrics << metric(QStringLiteral("designCrosscheck"),
                                   I18n::t("Design WMI vs powercfg check"),
                                   match ? I18n::t("match")
                                         : I18n::t("mismatch %1 vs %2",
                                                   QString::number(*battery.designCapacityMWh),
                                                   QString::number(*battery.powercfgDesignCapacityMWh)),
                                   {},
                                   QStringLiteral("WMI BatteryStaticData vs powercfg /batteryreport"),
                                   true);
    }
    if (battery.fullChargeCapacityMWh && battery.powercfgFullChargeCapacityMWh) {
        const bool match = *battery.fullChargeCapacityMWh == *battery.powercfgFullChargeCapacityMWh;
        snapshot.metrics << metric(QStringLiteral("fullCrosscheck"),
                                   I18n::t("Full WMI vs powercfg check"),
                                   match ? I18n::t("match")
                                         : I18n::t("mismatch %1 vs %2",
                                                   QString::number(*battery.fullChargeCapacityMWh),
                                                   QString::number(*battery.powercfgFullChargeCapacityMWh)),
                                   {},
                                   QStringLiteral("WMI BatteryFullChargedCapacity vs powercfg /batteryreport"),
                                   true);
    }
    if (!battery.name.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("name"), I18n::t("Battery name"), battery.name);
    }

    if (!battery.statusText.isEmpty()) {
        snapshot.metrics << metric(QStringLiteral("status"), I18n::t("Status"), battery.statusText);
    }

    snapshot.metrics << metric(QStringLiteral("limitNote"),
                               I18n::t("About charge limit"),
                               health.chargeLimitNote);

    snapshot.automaticSucceeded = battery.present || battery.chargePercent.has_value()
        || battery.designCapacityMWh.has_value() || battery.fullChargeCapacityMWh.has_value();
    snapshot.automaticMessage = snapshot.automaticSucceeded
        ? I18n::t("System power information was read. Wear is calculated only with valid Design Capacity and Full Charge Capacity. "
                  "Charge limit is not wear.")
        : I18n::t("Could not confirm a battery is present. On a laptop, check the battery and powercfg report separately.");
    return snapshot;
}

DiagnosticResult BatteryDiagnostics::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto designMetric = findMetric(snapshot, QStringLiteral("design"));
    const auto fullMetric = findMetric(snapshot, QStringLiteral("full"));
    const auto presentMetric = findMetric(snapshot, QStringLiteral("present"));
    const auto chargeMetric = findMetric(snapshot, QStringLiteral("charge"));
    const auto limitMetric = findMetric(snapshot, QStringLiteral("chargeLimit"));
    const auto trustMetric = findMetric(snapshot, QStringLiteral("chargeLimitTrust"));

    BatteryHealthInput input;
    if (designMetric && designMetric->available) {
        input.designCapacityMWh = designMetric->value.toUInt();
    }
    if (fullMetric && fullMetric->available) {
        input.fullChargeCapacityMWh = fullMetric->value.toUInt();
    }
    if (chargeMetric && chargeMetric->available) {
        input.chargePercent = chargeMetric->value.toInt();
    }
    if (limitMetric && limitMetric->available) {
        input.chargeLimitPercent = limitMetric->value.toInt();
        input.chargeLimitSource = limitMetric->source;
        if (trustMetric && trustMetric->value == chargeLimitTrustLabel(ChargeLimitTrust::UserReported)) {
            input.chargeLimitTrust = ChargeLimitTrust::UserReported;
        } else if (input.chargeLimitPercent.has_value()) {
            input.chargeLimitTrust = ChargeLimitTrust::Detected;
        }
    }

    if (!snapshot.manualSummary.trimmed().isEmpty()) {
        const QStringList parts = snapshot.manualSummary.split(QLatin1Char(';'), Qt::SkipEmptyParts);
        for (const QString &part : parts) {
            const QStringList pair = part.split(QLatin1Char('='));
            if (pair.size() != 2) {
                continue;
            }
            const QString key = pair[0].trimmed().toLower();
            const quint32 value = pair[1].trimmed().toUInt();
            if (key.contains(QStringLiteral("design"))
                && (!input.designCapacityMWh.has_value() || *input.designCapacityMWh == 0)) {
                input.designCapacityMWh = value;
            } else if (key.contains(QStringLiteral("full"))
                       && (!input.fullChargeCapacityMWh.has_value() || *input.fullChargeCapacityMWh == 0)) {
                input.fullChargeCapacityMWh = value;
            } else if (key.contains(QStringLiteral("chargelimit")) || key == QStringLiteral("limit")) {
                if (value >= 20 && value <= 100) {
                    input.chargeLimitPercent = static_cast<int>(value);
                    input.chargeLimitTrust = ChargeLimitTrust::UserReported;
                    input.chargeLimitSource = QStringLiteral("USER_REPORTED");
                }
            }
        }
    }

    if (presentMetric && presentMetric->available && presentMetric->value == I18n::t("No")
        && (!input.designCapacityMWh.has_value() || *input.designCapacityMWh == 0)
        && (!input.fullChargeCapacityMWh.has_value() || *input.fullChargeCapacityMWh == 0)) {
        auto result = makeResult(HealthStatus::Attention,
                                 I18n::t("Battery not detected by the system"),
                                 I18n::t("Windows does not report a battery. On a laptop, verify charging and the powercfg report manually."),
                                 snapshot);
        result.recommendations << I18n::t("Check whether the battery appears in powercfg /batteryreport.");
        return result;
    }

    const BatteryHealthAssessment health = assessBatteryHealth(input);
    DiagnosticSnapshot enriched = snapshot;
    if (health.wearPercent.has_value() && !findMetric(snapshot, QStringLiteral("wear"))) {
        enriched.metrics << metric(QStringLiteral("wear"),
                                   I18n::t("Estimated wear"),
                                   QString::number(*health.wearPercent, 'f', 1),
                                   QStringLiteral("%"),
                                   snapshot.mode == CollectionMode::Manual ? QStringLiteral("manual")
                                                                           : QStringLiteral("calculated"));
    }
    if (health.chargeLimitPercent.has_value() && !findMetric(snapshot, QStringLiteral("chargeLimit"))) {
        enriched.metrics << metric(QStringLiteral("chargeLimit"),
                                   I18n::t("Charge limit"),
                                   QString::number(*health.chargeLimitPercent),
                                   QStringLiteral("%"),
                                   chargeLimitTrustLabel(health.chargeLimitTrust));
        enriched.metrics << metric(QStringLiteral("chargeLimitTrust"),
                                   I18n::t("Charge limit trust"),
                                   chargeLimitTrustLabel(health.chargeLimitTrust));
    }

    QString headline;
    switch (health.status) {
    case HealthStatus::Good:
        headline = health.wearPercent.has_value() && *health.wearPercent <= 0.05
            ? I18n::t("Battery wear about 0%")
            : I18n::t("Battery condition is normal");
        break;
    case HealthStatus::Attention:
        headline = I18n::t("Noticeable battery wear");
        break;
    case HealthStatus::Problem:
        headline = I18n::t("Heavy battery wear");
        break;
    default:
        headline = I18n::t("Insufficient wear data");
        break;
    }

    auto result = makeResult(health.status, headline, health.explanation, enriched);
    result.recommendations << chargeLimitNotWearMessage();
    if (health.status == HealthStatus::InsufficientData) {
        result.recommendations << I18n::t("Run powercfg /batteryreport and enter Design Capacity and Full Charge Capacity.");
        result.recommendations << I18n::t("Do not treat 70–80% charge as proof of wear.");
    } else {
        result.recommendations << I18n::t("Compare capacities with the battery report. Charge limit is not subtracted from 100% and is not called wear.");
    }
    return result;
}

} // namespace lc