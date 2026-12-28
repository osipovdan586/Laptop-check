#include "DiagnosticEngine/DiagnosticSession.h"
#include "DiagnosticEngine/IDiagnosticModule.h"
#include "HealthAnalyzer/HealthAnalyzer.h"
#include "ManualDiagnostics/ManualDiagnostics.h"

#include <QCoreApplication>
#include <iostream>
#include <memory>
#include <vector>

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

class FakeModule final : public IDiagnosticModule {
public:
    FakeModule(QString id, QString title, CheckKind kind = CheckKind::Automatic)
        : m_id(std::move(id))
        , m_title(std::move(title))
        , m_kind(kind)
    {
    }

    QString id() const override { return m_id; }
    QString title() const override { return m_title; }
    QString shortDescription() const override { return m_title; }
    QString category() const override { return QStringLiteral("test"); }
    DiagnosticGuide guide() const override { return {}; }
    CollectionMode preferredMode() const override
    {
        return m_kind == CheckKind::Manual ? CollectionMode::Interactive : CollectionMode::Automatic;
    }
    bool isDemonstration() const override { return false; }
    CheckKind checkKind() const override { return m_kind; }
    DiagnosticSnapshot collectAutomatic() override { return {}; }
    DiagnosticSnapshot collectFromHardware(const HardwareSnapshot &) override { return {}; }
    DiagnosticResult analyze(const DiagnosticSnapshot &) const override { return {}; }

private:
    QString m_id;
    QString m_title;
    CheckKind m_kind;
};

DiagnosticResult autoResult(const QString &id,
                            const QString &title,
                            HealthStatus status,
                            const QString &headline)
{
    DiagnosticResult result;
    result.moduleId = id;
    result.moduleTitle = title;
    result.status = status;
    result.headline = headline;
    result.summary = headline;
    result.checkKind = CheckKind::Automatic;
    result.collectionAttempted = true;
    result.collectionSucceeded = status != HealthStatus::InsufficientData
        && status != HealthStatus::Error
        && status != HealthStatus::NotChecked;
    return result;
}

std::vector<std::unique_ptr<IDiagnosticModule>> standardModules()
{
    std::vector<std::unique_ptr<IDiagnosticModule>> modules;
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("overview"), QStringLiteral("Обзор")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("cpu"), QStringLiteral("Процессор")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("ram"), QStringLiteral("Оперативная память")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("storage"), QStringLiteral("Накопитель")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("battery"), QStringLiteral("Аккумулятор")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("gpu"), QStringLiteral("Видеокарта")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("network"), QStringLiteral("Сеть")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("windows"), QStringLiteral("Windows")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("cooling"), QStringLiteral("Охлаждение")));
    modules.emplace_back(std::make_unique<FakeModule>(QStringLiteral("bios"), QStringLiteral("BIOS")));
    return modules;
}

void fillHealthyAutos(DiagnosticSession &session, HealthStatus battery = HealthStatus::Good,
                      HealthStatus storage = HealthStatus::Good,
                      HealthStatus ram = HealthStatus::InsufficientData)
{
    session.storeResult(autoResult(QStringLiteral("overview"), QStringLiteral("Обзор"),
                                   HealthStatus::Attention, QStringLiteral("Модель определена")));
    session.storeResult(autoResult(QStringLiteral("cpu"), QStringLiteral("Процессор"),
                                   HealthStatus::Good, QStringLiteral("Intel Core i7-14700HX, Status OK")));
    session.storeResult(autoResult(QStringLiteral("ram"), QStringLiteral("Оперативная память"),
                                   ram, QStringLiteral("32 ГБ получены, Windows Memory Diagnostic нет")));
    session.storeResult(autoResult(QStringLiteral("storage"), QStringLiteral("Накопитель"),
                                   storage, storage == HealthStatus::Good
                                       ? QStringLiteral("NVMe SMART без критических предупреждений")
                                       : QStringLiteral("SMART недоступен")));
    session.storeResult(autoResult(QStringLiteral("battery"), QStringLiteral("Аккумулятор"),
                                   battery, QStringLiteral("Состояние аккумулятора")));
    session.storeResult(autoResult(QStringLiteral("gpu"), QStringLiteral("Видеокарта"),
                                   HealthStatus::Good, QStringLiteral("NVIDIA GeForce RTX 4070, Status OK")));
    session.storeResult(autoResult(QStringLiteral("network"), QStringLiteral("Сеть"),
                                   HealthStatus::Good, QStringLiteral("Адаптеры без ошибки устройства")));
    session.storeResult(autoResult(QStringLiteral("windows"), QStringLiteral("Windows"),
                                   HealthStatus::Good, QStringLiteral("Критических следов нет")));
    session.storeResult(autoResult(QStringLiteral("cooling"), QStringLiteral("Охлаждение"),
                                   HealthStatus::ManualCheckRequired,
                                   QStringLiteral("ACPI-температура недоступна")));
    session.storeResult(autoResult(QStringLiteral("bios"), QStringLiteral("BIOS"),
                                   HealthStatus::Attention, QStringLiteral("Версия BIOS получена")));
}

QString verdictName(OverallVerdict verdict)
{
    return overallVerdictLabel(verdict);
}

void testHealthyGamingGood()
{
    DiagnosticSession session;
    fillHealthyAutos(session);
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict == OverallVerdict::Good, "healthy_gaming_gpu_is_good",
           QStringLiteral("verdict=%1 score=%2")
               .arg(verdictName(assessment.verdict))
               .arg(assessment.score));
    expect(assessment.score == 100, "healthy_gaming_score_100",
           QStringLiteral("score=%1").arg(assessment.score));
    bool ramPenalized = false;
    bool coolingPenalized = false;
    for (const ScoreFactor &item : assessment.scoreBreakdown) {
        if (item.component.contains(QStringLiteral("память")) && item.points < 0) {
            ramPenalized = true;
        }
        if (item.component.contains(QStringLiteral("хлажден")) && item.points < 0) {
            coolingPenalized = true;
        }
    }
    expect(!ramPenalized, "ram_insufficient_data_not_penalized");
    expect(!coolingPenalized, "missing_acpi_temp_not_penalized");
}

void testMildBatteryWearNotBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session, HealthStatus::Attention);
    session.storeResult(autoResult(QStringLiteral("battery"), QStringLiteral("Аккумулятор"),
                                   HealthStatus::Attention, QStringLiteral("Умеренный износ аккумулятора 75%")));
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict == OverallVerdict::Medium, "mild_battery_wear_is_medium",
           QStringLiteral("verdict=%1").arg(verdictName(assessment.verdict)));
    expect(assessment.verdict != OverallVerdict::Bad, "mild_battery_wear_not_bad");
}

void testNoticeableBatteryWearNotBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session, HealthStatus::Attention);
    session.storeResult(autoResult(QStringLiteral("battery"), QStringLiteral("Аккумулятор"),
                                   HealthStatus::Attention, QStringLiteral("Заметный износ аккумулятора 65%")));
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict != OverallVerdict::Bad, "battery_65_percent_not_bad",
           QStringLiteral("verdict=%1").arg(verdictName(assessment.verdict)));
    expect(assessment.verdict == OverallVerdict::Medium, "battery_65_percent_is_medium");
}

void testSevereBatteryWearNotAutoBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session, HealthStatus::Problem);
    session.storeResult(autoResult(QStringLiteral("battery"), QStringLiteral("Аккумулятор"),
                                   HealthStatus::Problem, QStringLiteral("Сильный износ аккумулятора 40%")));
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict != OverallVerdict::Bad, "battery_wear_alone_not_critical_bad",
           QStringLiteral("verdict=%1").arg(verdictName(assessment.verdict)));
    expect(assessment.verdict == OverallVerdict::Medium, "severe_battery_wear_is_medium");
}

void testMissingSmartNotBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session, HealthStatus::Good, HealthStatus::InsufficientData);
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict != OverallVerdict::Bad, "missing_smart_not_bad",
           QStringLiteral("verdict=%1").arg(verdictName(assessment.verdict)));
    expect(assessment.verdict == OverallVerdict::Good, "missing_smart_healthy_rest_is_good",
           QStringLiteral("verdict=%1 score=%2")
               .arg(verdictName(assessment.verdict))
               .arg(assessment.score));
    bool storagePenalized = false;
    for (const ScoreFactor &item : assessment.scoreBreakdown) {
        if (item.component.contains(QStringLiteral("акопит")) && item.points < 0) {
            storagePenalized = true;
        }
    }
    expect(!storagePenalized, "missing_smart_does_not_deduct_points");
}

void testConfirmedStorageFailureIsBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session, HealthStatus::Good, HealthStatus::Problem);
    session.storeResult(autoResult(QStringLiteral("storage"), QStringLiteral("Накопитель"),
                                   HealthStatus::Problem, QStringLiteral("SMART PredictFailure = да")));
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict == OverallVerdict::Bad, "predict_failure_is_bad",
           QStringLiteral("verdict=%1").arg(verdictName(assessment.verdict)));
    expect(!assessment.confirmedProblems.isEmpty(), "predict_failure_listed_as_confirmed");
}

void testCpuDeviceErrorIsBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session);
    session.storeResult(autoResult(QStringLiteral("cpu"), QStringLiteral("Процессор"),
                                   HealthStatus::Problem, QStringLiteral("Windows сообщает о проблеме процессора")));
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict == OverallVerdict::Bad, "cpu_device_error_is_bad");
}

void testManyMinorRemarksNotBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session, HealthStatus::Attention, HealthStatus::Attention);
    session.storeResult(autoResult(QStringLiteral("windows"), QStringLiteral("Windows"),
                                   HealthStatus::Attention, QStringLiteral("Есть системные замечания")));
    session.storeResult(autoResult(QStringLiteral("network"), QStringLiteral("Сеть"),
                                   HealthStatus::Attention, QStringLiteral("Связь не проверялась")));
    const ManualTest display = ManualDiagnostics::testById(QStringLiteral("display"));
    const ManualTest keyboard = ManualDiagnostics::testById(QStringLiteral("keyboard"));
    const ManualTest chassis = ManualDiagnostics::testById(QStringLiteral("chassis"));
    const ManualTest ports = ManualDiagnostics::testById(QStringLiteral("ports"));
    const ManualTest speakers = ManualDiagnostics::testById(QStringLiteral("speakers"));
    ManualTestResult medium;
    medium.grade = ManualGrade::Medium;
    session.storeResult(ManualDiagnostics::toResult(display, medium));
    session.storeResult(ManualDiagnostics::toResult(keyboard, medium));
    session.storeResult(ManualDiagnostics::toResult(chassis, medium));
    session.storeResult(ManualDiagnostics::toResult(ports, medium));
    session.storeResult(ManualDiagnostics::toResult(speakers, medium));
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict == OverallVerdict::Medium, "many_nits_are_medium",
           QStringLiteral("verdict=%1 score=%2")
               .arg(verdictName(assessment.verdict))
               .arg(assessment.score));
    expect(assessment.verdict != OverallVerdict::Bad, "many_nits_not_escalated_to_bad",
           QStringLiteral("score=%1").arg(assessment.score));
}

void testUntestedManualsDoNotBlockGood()
{
    DiagnosticSession session;
    fillHealthyAutos(session);
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.manualChecked == 0, "manuals_untested_count_zero");
    expect(assessment.verdict == OverallVerdict::Good, "untested_manuals_do_not_block_good");
    expect(!assessment.untested.isEmpty(), "untested_manuals_listed_for_transparency");
}

void testUserConfirmedBadIsBad()
{
    DiagnosticSession session;
    fillHealthyAutos(session);
    const ManualTest display = ManualDiagnostics::testById(QStringLiteral("display"));
    ManualTestResult bad;
    bad.grade = ManualGrade::Bad;
    session.storeResult(ManualDiagnostics::toResult(display, bad));
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(assessment.verdict == OverallVerdict::Bad, "user_confirmed_display_bad_is_overall_bad");
}

void testScoreBreakdownPresent()
{
    DiagnosticSession session;
    fillHealthyAutos(session, HealthStatus::Attention);
    const auto modules = standardModules();
    const OverallAssessment assessment = HealthAnalyzer().analyze(session, modules);
    expect(!assessment.scoreBreakdown.isEmpty(), "score_breakdown_not_empty");
    expect(!assessment.verdictReasons.isEmpty(), "verdict_reasons_not_empty");
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LaptopCheckScoringTests"));
    app.setOrganizationName(QStringLiteral("LaptopCheck"));

    testHealthyGamingGood();
    testMildBatteryWearNotBad();
    testNoticeableBatteryWearNotBad();
    testSevereBatteryWearNotAutoBad();
    testMissingSmartNotBad();
    testConfirmedStorageFailureIsBad();
    testCpuDeviceErrorIsBad();
    testManyMinorRemarksNotBad();
    testUntestedManualsDoNotBlockGood();
    testUserConfirmedBadIsBad();
    testScoreBreakdownPresent();

    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
