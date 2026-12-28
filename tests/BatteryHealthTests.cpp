#include "BatteryDiagnostics/BatteryHealth.h"

#include <QCoreApplication>
#include <cmath>
#include <iostream>

using namespace lc;

namespace {

int g_failed = 0;
int g_passed = 0;

void expect(bool ok, const char *name, const QString &detail = {})
{
    if (ok) {
        ++g_passed;
        std::cout << "PASS  " << name << "\n";
        return;
    }
    ++g_failed;
    std::cout << "FAIL  " << name;
    if (!detail.isEmpty()) {
        std::cout << " — " << detail.toStdString();
    }
    std::cout << "\n";
}

bool wearEquals(const std::optional<double> &wear, double expected)
{
    return wear.has_value() && std::fabs(*wear - expected) < 0.05;
}

BatteryHealthInput capacities(quint32 design, quint32 full, int chargeLimit, int chargePercent)
{
    BatteryHealthInput input;
    input.designCapacityMWh = design;
    input.fullChargeCapacityMWh = full;
    input.chargeLimitPercent = chargeLimit;
    input.chargeLimitTrust = ChargeLimitTrust::UserReported;
    input.chargePercent = chargePercent;
    return input;
}

void test1_fullEqualsDesign_limit80_wear0()
{
    const BatteryHealthAssessment result = assessBatteryHealth(capacities(60000, 60000, 80, 80));
    expect(wearEquals(result.wearPercent, 0.0), "test1_wear_0",
           result.wearPercent ? QString::number(*result.wearPercent, 'f', 2) : QStringLiteral("none"));
    expect(result.status == HealthStatus::Good, "test1_status_good", batteryHealthCode(result.status));
    expect(result.chargeLimitPercent == 80, "test1_limit_kept");
    expect(result.chargeLimitPercent.has_value() && result.wearPercent.has_value()
               && std::fabs(*result.wearPercent - (100.0 - *result.chargeLimitPercent)) > 1.0,
           "test1_limit_is_not_wear");
}

void test2_full54000_limit80_wear10()
{
    const BatteryHealthAssessment result = assessBatteryHealth(capacities(60000, 54000, 80, 80));
    expect(wearEquals(result.wearPercent, 10.0), "test2_wear_10",
           result.wearPercent ? QString::number(*result.wearPercent, 'f', 2) : QStringLiteral("none"));
    expect(result.status == HealthStatus::Good, "test2_status_good", batteryHealthCode(result.status));
}

void test3_full48000_limit70_wear20()
{
    const BatteryHealthAssessment result = assessBatteryHealth(capacities(60000, 48000, 70, 70));
    expect(wearEquals(result.wearPercent, 20.0), "test3_wear_20",
           result.wearPercent ? QString::number(*result.wearPercent, 'f', 2) : QStringLiteral("none"));
    expect(result.status == HealthStatus::Good, "test3_status_good", batteryHealthCode(result.status));
}

void test4_missingDesign_insufficient()
{
    BatteryHealthInput input;
    input.fullChargeCapacityMWh = 60000;
    input.chargePercent = 70;
    input.chargeLimitPercent = 70;
    const BatteryHealthAssessment result = assessBatteryHealth(input);
    expect(!result.wearPercent.has_value(), "test4_no_wear");
    expect(result.status == HealthStatus::InsufficientData, "test4_insufficient_data",
           batteryHealthCode(result.status));
    expect(batteryHealthCode(result.status) == QStringLiteral("INSUFFICIENT_DATA"),
           "test4_code_insufficient_data");
}

void test5_missingFull_insufficient()
{
    BatteryHealthInput input;
    input.designCapacityMWh = 60000;
    input.chargePercent = 80;
    input.chargeLimitPercent = 80;
    const BatteryHealthAssessment result = assessBatteryHealth(input);
    expect(!result.wearPercent.has_value(), "test5_no_wear");
    expect(result.status == HealthStatus::InsufficientData, "test5_insufficient_data",
           batteryHealthCode(result.status));
}

void test6_charge70_limit70_fullEqualsDesign_wear0()
{
    const BatteryHealthAssessment result = assessBatteryHealth(capacities(60000, 60000, 70, 70));
    expect(wearEquals(result.wearPercent, 0.0), "test6_wear_0",
           result.wearPercent ? QString::number(*result.wearPercent, 'f', 2) : QStringLiteral("none"));
    expect(result.status == HealthStatus::Good, "test6_status_good", batteryHealthCode(result.status));
    expect(result.status != HealthStatus::Problem, "test6_not_bad_because_of_limit");
    expect(result.explanation.contains(QStringLiteral("matches the charge limit")),
           "test6_explains_limit_is_not_wear");
}

void test7_charge80_limit80_fullEqualsDesign_wear0()
{
    const BatteryHealthAssessment result = assessBatteryHealth(capacities(60000, 60000, 80, 80));
    expect(wearEquals(result.wearPercent, 0.0), "test7_wear_0",
           result.wearPercent ? QString::number(*result.wearPercent, 'f', 2) : QStringLiteral("none"));
    expect(result.status == HealthStatus::Good, "test7_status_good", batteryHealthCode(result.status));
    expect(result.status != HealthStatus::Problem, "test7_not_bad_because_of_limit");
}

void testChargePercentIsNotWear()
{
    BatteryHealthInput input;
    input.chargePercent = 70;
    input.chargeLimitPercent = 70;
    const BatteryHealthAssessment result = assessBatteryHealth(input);
    expect(result.status == HealthStatus::InsufficientData, "charge_only_is_not_wear");
    expect(!result.wearPercent.has_value(), "charge_only_has_no_wear_value");
}

void testFccMatchingLimitIsNotWear()
{
    const BatteryHealthAssessment result = assessBatteryHealth(capacities(60000, 48000, 80, 80));
    expect(result.status == HealthStatus::Good, "limit_match_status_good", batteryHealthCode(result.status));
    expect(result.status != HealthStatus::Problem, "limit_match_not_bad");
    expect(!result.wearPercent.has_value(), "limit_match_does_not_invent_wear");
    expect(result.chargeLimitExplainsCapacity, "limit_match_flag");
    expect(result.explanation.contains(QStringLiteral("is not a fault")),
           "limit_match_explains_not_fault");
}

void testSevereWearBeyondLimitStillReported()
{
    const BatteryHealthAssessment result = assessBatteryHealth(capacities(60000, 24000, 80, 80));
    expect(result.wearPercent.has_value(), "severe_beyond_limit_has_wear");
    expect(result.status != HealthStatus::Good, "severe_beyond_limit_not_auto_good",
           batteryHealthCode(result.status));
    expect(result.explanation.contains(QStringLiteral("is not a fault")),
           "severe_still_mentions_limit_is_not_the_fault");
}

void testChargeNot100IsNotBad()
{
    BatteryHealthInput input = capacities(60000, 60000, 80, 80);
    const BatteryHealthAssessment result = assessBatteryHealth(input);
    expect(result.status == HealthStatus::Good, "stopped_at_limit_not_bad");
    expect(result.status != HealthStatus::Problem, "stopped_at_limit_not_problem");
}

void testUserReportedTrust()
{
    BatterySnapshot battery;
    battery.chargeLimitPercent = 80;
    battery.chargeLimitTrust = ChargeLimitTrust::UserReported;
    battery.chargeLimitSource = QStringLiteral("USER_REPORTED");
    const BatteryHealthAssessment result = assessBatteryHealth(batteryHealthInputFromSnapshot(battery));
    expect(result.chargeLimitTrust == ChargeLimitTrust::UserReported, "manual_limit_user_reported");
    expect(chargeLimitTrustLabel(result.chargeLimitTrust) == QStringLiteral("USER_REPORTED"),
           "manual_limit_not_verified");
    expect(chargeLimitTrustLabel(result.chargeLimitTrust) != QStringLiteral("VERIFIED"),
           "manual_limit_label_not_verified");
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    test1_fullEqualsDesign_limit80_wear0();
    test2_full54000_limit80_wear10();
    test3_full48000_limit70_wear20();
    test4_missingDesign_insufficient();
    test5_missingFull_insufficient();
    test6_charge70_limit70_fullEqualsDesign_wear0();
    test7_charge80_limit80_fullEqualsDesign_wear0();
    testChargePercentIsNotWear();
    testFccMatchingLimitIsNotWear();
    testSevereWearBeyondLimitStillReported();
    testChargeNot100IsNotBad();
    testUserReportedTrust();
    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
