#pragma once

#include "core/Types.h"

namespace lc {

struct BatteryHealthInput {
    std::optional<quint32> designCapacityMWh;
    std::optional<quint32> fullChargeCapacityMWh;
    std::optional<int> chargePercent;
    std::optional<int> chargeLimitPercent;
    ChargeLimitTrust chargeLimitTrust = ChargeLimitTrust::Unknown;
    QString chargeLimitSource;
};

struct BatteryHealthAssessment {
    std::optional<double> wearPercent;
    std::optional<double> remainingCapacityPercent;
    std::optional<double> wearBeyondLimitPercent;
    bool chargeLimitExplainsCapacity = false;
    HealthStatus status = HealthStatus::InsufficientData;
    QString explanation;
    std::optional<int> chargeLimitPercent;
    ChargeLimitTrust chargeLimitTrust = ChargeLimitTrust::Unknown;
    QString chargeLimitDisplay;
    QString chargeLimitNote;
    QString chargeLimitSource;
};

BatteryHealthInput batteryHealthInputFromSnapshot(const BatterySnapshot &battery);
BatteryHealthAssessment assessBatteryHealth(const BatteryHealthInput &input);
void applyBatteryHealth(BatterySnapshot &battery);
void overlayUserReportedChargeLimit(BatterySnapshot &battery);
std::optional<int> userReportedChargeLimitPercent();
QString formatBatteryCardText(const BatterySnapshot &battery);
QString chargeLimitUnknownMessage();
QString chargeLimitNotWearMessage();

} // namespace lc
