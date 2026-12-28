#include "BatteryDiagnostics/BatteryHealth.h"

#include "i18n/I18n.h"

#include <QSettings>
#include <QStringList>
#include <cmath>

namespace lc {
namespace {

constexpr double kWearGoodMax = 20.0;
constexpr double kWearWarningMax = 50.0;
constexpr double kMinPlausibleDesignMWh = 1000.0;
constexpr double kMinFullToDesignRatio = 0.05;
constexpr double kMaxFullToDesignRatio = 1.5;
constexpr double kMildOverDesignRatio = 1.25;
constexpr double kChargeLimitMatchPoints = 8.0;

QString defaultUnknownLimitMessage()
{
    return I18n::t(
        "Could not determine the charge limit automatically. "
        "It may be configured in BIOS or the manufacturer's utility.");
}

HealthStatus statusFromWear(double wearPercent)
{
    if (wearPercent <= kWearGoodMax) {
        return HealthStatus::Good;
    }
    if (wearPercent <= kWearWarningMax) {
        return HealthStatus::Attention;
    }
    return HealthStatus::Problem;
}

QString wearHeadline(double wearPercent, HealthStatus status)
{
    if (status == HealthStatus::Good) {
        return wearPercent <= 0.05
            ? I18n::t("Estimated wear is about 0%. The charge limit is not included in this calculation.")
            : I18n::t(
                  "Estimated wear is about %1%. This is the ratio of Design Capacity and Full Charge Capacity, "
                  "not the current charge percentage or charge limit.",
                  QString::number(wearPercent, 'f', 1));
    }
    if (status == HealthStatus::Attention) {
        return I18n::t(
            "Estimated wear is about %1%. Battery life is already worse than a new battery. "
            "This is not proof of a controller failure and is not caused by the charge limit.",
            QString::number(wearPercent, 'f', 1));
    }
    return I18n::t(
        "Estimated wear is about %1%. Battery replacement is likely. "
        "This is an estimate from capacities, not from the current charge percentage.",
        QString::number(wearPercent, 'f', 1));
}

} // namespace

QString chargeLimitUnknownMessage()
{
    return defaultUnknownLimitMessage();
}

QString chargeLimitNotWearMessage()
{
    return I18n::t("Maximum charge limit is enabled. It is not a fault of the battery.");
}

BatteryHealthInput batteryHealthInputFromSnapshot(const BatterySnapshot &battery)
{
    BatteryHealthInput input;
    input.designCapacityMWh = battery.designCapacityMWh;
    input.fullChargeCapacityMWh = battery.fullChargeCapacityMWh;
    input.chargePercent = battery.chargePercent;
    input.chargeLimitPercent = battery.chargeLimitPercent;
    input.chargeLimitTrust = battery.chargeLimitTrust;
    input.chargeLimitSource = battery.chargeLimitSource;
    return input;
}

BatteryHealthAssessment assessBatteryHealth(const BatteryHealthInput &input)
{
    BatteryHealthAssessment result;
    result.chargeLimitPercent = input.chargeLimitPercent;
    result.chargeLimitTrust = input.chargeLimitTrust;
    result.chargeLimitSource = input.chargeLimitSource;
    if (input.chargeLimitPercent.has_value() && *input.chargeLimitPercent > 0) {
        result.chargeLimitDisplay = QStringLiteral("%1%").arg(*input.chargeLimitPercent);
        if (input.chargeLimitTrust == ChargeLimitTrust::UserReported) {
            result.chargeLimitNote = I18n::t("Charge limit reported by the user (%1). This is USER_REPORTED, not VERIFIED. ",
                                             chargeLimitTrustLabel(ChargeLimitTrust::UserReported))
                                     + chargeLimitNotWearMessage();
        } else if (input.chargeLimitTrust == ChargeLimitTrust::Detected) {
            result.chargeLimitNote = I18n::t("Charge limit obtained from %1. ",
                                             input.chargeLimitSource.isEmpty()
                                                 ? I18n::t("system interface")
                                                 : input.chargeLimitSource)
                                     + chargeLimitNotWearMessage();
        } else {
            result.chargeLimitNote = chargeLimitNotWearMessage();
        }
    } else {
        result.chargeLimitDisplay = I18n::t("Not determined");
        result.chargeLimitNote = defaultUnknownLimitMessage() + QLatin1Char(' ') + chargeLimitNotWearMessage();
    }

    const bool hasDesign = input.designCapacityMWh.has_value() && *input.designCapacityMWh > 0;
    const bool hasFull = input.fullChargeCapacityMWh.has_value() && *input.fullChargeCapacityMWh > 0;
    if (!hasDesign || !hasFull) {
        result.status = HealthStatus::InsufficientData;
        if (!hasDesign && !hasFull) {
            result.explanation = I18n::t(
                "Insufficient wear data: no Design Capacity and Full Charge Capacity. "
                "Current charge and charge limit are not used for wear calculation.");
        } else if (!hasDesign) {
            result.explanation = I18n::t(
                "Insufficient wear data: no Design Capacity. "
                "Current charge percentage and charge limit are not substituted for factory capacity.");
        } else {
            result.explanation = I18n::t(
                "Insufficient wear data: no Full Charge Capacity. "
                "Current charge percentage and charge limit are not substituted for actual capacity.");
        }
        return result;
    }

    const double design = static_cast<double>(*input.designCapacityMWh);
    const double full = static_cast<double>(*input.fullChargeCapacityMWh);
    const double ratio = full / design;

    if (design < kMinPlausibleDesignMWh || ratio < kMinFullToDesignRatio || ratio > kMaxFullToDesignRatio) {
        result.status = HealthStatus::InsufficientData;
        result.explanation = I18n::t(
                                 "Capacities were read but values look implausible (Design %1 mWh, Full %2 mWh). "
                                 "Wear is not calculated; missing plausible data is not a fault.",
                                 QString::number(*input.designCapacityMWh),
                                 QString::number(*input.fullChargeCapacityMWh));
        return result;
    }

    result.remainingCapacityPercent = ratio * 100.0;
    double wear = (1.0 - ratio) * 100.0;
    if (wear < 0.0) {
        wear = 0.0;
    }

    if (ratio > kMildOverDesignRatio && ratio <= kMaxFullToDesignRatio) {
        result.wearPercent = 0.0;
        result.status = HealthStatus::Attention;
        result.explanation = I18n::t(
                                 "Full Charge Capacity is above Design Capacity (%1 > %2 mWh). "
                                 "Wear is taken as 0%, but the data is contradictory. Charge limit does not affect this conclusion.",
                                 QString::number(*input.fullChargeCapacityMWh),
                                 QString::number(*input.designCapacityMWh));
        return result;
    }

    const bool hasLimit = input.chargeLimitPercent.has_value()
        && *input.chargeLimitPercent >= 20 && *input.chargeLimitPercent < 100;
    if (hasLimit) {
        const double limit = static_cast<double>(*input.chargeLimitPercent);
        const double remaining = ratio * 100.0;
        const double expectedClipped = design * limit / 100.0;
        const bool matchesLimit = std::fabs(remaining - limit) <= kChargeLimitMatchPoints;
        double beyond = 0.0;
        if (expectedClipped > 0.0) {
            beyond = (1.0 - full / expectedClipped) * 100.0;
            if (beyond < 0.0) {
                beyond = 0.0;
            }
        }
        result.wearBeyondLimitPercent = beyond;
        result.chargeLimitExplainsCapacity = matchesLimit;

        if (matchesLimit) {
            result.wearPercent = std::nullopt;
            result.status = HealthStatus::Good;
            result.explanation = chargeLimitNotWearMessage()
                + QLatin1Char(' ')
                + I18n::t(
                      "Full Charge Capacity (%1 mWh) is close to the %2% limit of Design Capacity. "
                      "This is not proven wear and is not a fault. Capacity-based wear is not derived in this case.",
                      QString::number(*input.fullChargeCapacityMWh),
                      QString::number(*input.chargeLimitPercent));
            return result;
        }

        result.wearPercent = wear;
        if (beyond <= kWearGoodMax) {
            result.status = HealthStatus::Good;
            result.explanation = chargeLimitNotWearMessage()
                + QLatin1Char(' ')
                + I18n::t(
                      "Estimated wear from Design/Full Charge: %1%. "
                      "Relative to the %2% limit, additional reduction is about %3%. "
                      "Available data do not show a significant fault.",
                      QString::number(wear, 'f', 1),
                      QString::number(*input.chargeLimitPercent),
                      QString::number(beyond, 'f', 1));
        } else {
            result.status = statusFromWear(beyond);
            result.explanation = wearHeadline(beyond, result.status)
                + QLatin1Char(' ') + chargeLimitNotWearMessage()
                + QLatin1Char(' ')
                + I18n::t("Wear is calculated from capacities, not from charge stopping at %1%.",
                          QString::number(*input.chargeLimitPercent));
        }
        if (input.chargePercent.has_value() && *input.chargePercent == *input.chargeLimitPercent) {
            result.explanation += QLatin1Char(' ')
                + I18n::t("Current charge %1% matches the charge limit and is not used as wear.",
                          QString::number(*input.chargePercent));
        }
        return result;
    }

    result.wearPercent = wear;
    result.status = statusFromWear(wear);
    result.explanation = wearHeadline(wear, result.status);
    if (input.chargePercent.has_value() && input.chargeLimitPercent.has_value()
        && *input.chargePercent == *input.chargeLimitPercent) {
        result.explanation += QLatin1Char(' ')
            + I18n::t("Current charge %1% matches the charge limit and is not used as wear.",
                      QString::number(*input.chargePercent));
    }
    return result;
}

void applyBatteryHealth(BatterySnapshot &battery)
{
    const BatteryHealthAssessment assessed = assessBatteryHealth(batteryHealthInputFromSnapshot(battery));
    battery.remainingPercent = assessed.remainingCapacityPercent;
    battery.wearPercent = assessed.wearPercent;
    battery.healthStatus = assessed.status;
    battery.healthExplanation = assessed.explanation;
    if (battery.chargeLimitPercent.has_value()) {
        if (battery.chargeLimitTrust == ChargeLimitTrust::Unknown) {
            battery.chargeLimitTrust = ChargeLimitTrust::Detected;
        }
        battery.chargeLimitMessage = assessed.chargeLimitNote;
    } else {
        battery.chargeLimitTrust = ChargeLimitTrust::Unknown;
        battery.chargeLimitMessage = assessed.chargeLimitNote;
    }
}

std::optional<int> userReportedChargeLimitPercent()
{
    QSettings settings(QStringLiteral("LaptopCheck"), QStringLiteral("LaptopCheck"));
    if (!settings.contains(QStringLiteral("userChargeLimitPercent"))) {
        return std::nullopt;
    }
    const int value = settings.value(QStringLiteral("userChargeLimitPercent"), -1).toInt();
    if (value < 20 || value > 100) {
        return std::nullopt;
    }
    return value;
}

void overlayUserReportedChargeLimit(BatterySnapshot &battery)
{
    const std::optional<int> reported = userReportedChargeLimitPercent();
    if (!reported.has_value()) {
        return;
    }
    battery.chargeLimitPercent = reported;
    battery.chargeLimitTrust = ChargeLimitTrust::UserReported;
    battery.chargeLimitSource = QStringLiteral("USER_REPORTED");
}

QString formatBatteryCardText(const BatterySnapshot &battery)
{
    const BatteryHealthAssessment assessed = assessBatteryHealth(batteryHealthInputFromSnapshot(battery));
    QStringList lines;
    if (battery.chargePercent.has_value()) {
        lines << I18n::t("Current charge: %1%.", QString::number(*battery.chargePercent));
    } else {
        lines << I18n::t("Current charge: could not be determined.");
    }
    lines << I18n::t("Charge limit: %1.", assessed.chargeLimitDisplay);
    if (assessed.chargeLimitTrust == ChargeLimitTrust::UserReported) {
        lines << I18n::t("Limit source: USER_REPORTED.");
    } else if (assessed.chargeLimitTrust == ChargeLimitTrust::Detected) {
        lines << I18n::t("Limit source: DETECTED (%1).",
                         battery.chargeLimitSource.isEmpty() ? I18n::t("system interface")
                                                             : battery.chargeLimitSource);
    }
    if (battery.designCapacityMWh.has_value()) {
        lines << I18n::t("Design capacity: %1 mWh.", QString::number(*battery.designCapacityMWh));
    } else {
        lines << I18n::t("Design capacity: could not be determined.");
    }
    if (battery.fullChargeCapacityMWh.has_value()) {
        lines << I18n::t("Full Charge Capacity: %1 mWh.", QString::number(*battery.fullChargeCapacityMWh));
    } else {
        lines << I18n::t("Full Charge Capacity: could not be determined.");
    }
    if (assessed.chargeLimitExplainsCapacity) {
        lines << I18n::t("Estimated wear: not separated from charge limit.");
    } else if (assessed.wearPercent.has_value()) {
        lines << I18n::t("Estimated wear: %1%.", QString::number(*assessed.wearPercent, 'f', 1));
    } else {
        lines << I18n::t("Estimated wear: insufficient data.");
    }
    lines << I18n::t("Battery condition: %1.", batteryHealthCode(assessed.status));
    if (!battery.statusText.isEmpty()) {
        lines << battery.statusText;
    }
    lines << assessed.explanation;
    lines << assessed.chargeLimitNote;
    return lines.join(QLatin1Char('\n'));
}

} // namespace lc