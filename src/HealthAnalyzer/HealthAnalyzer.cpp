#include "HealthAnalyzer/HealthAnalyzer.h"
#include "DiagnosticEngine/DeviceProfile.h"
#include "DiagnosticEngine/DiagnosticSession.h"
#include "ManualDiagnostics/ManualDiagnostics.h"

#include "i18n/I18n.h"

namespace lc {
namespace {

bool isIdentificationModule(const QString &id)
{
    return id == QStringLiteral("overview") || id == QStringLiteral("bios");
}

bool isBatteryWear(const QString &id)
{
    return id == QStringLiteral("battery");
}

IssueFinding finding(const QString &component,
                     const QString &problem,
                     const QString &data,
                     IssueSeverity severity,
                     const QString &confidence,
                     const QString &causes,
                     const QString &recommendation)
{
    IssueFinding item;
    item.component = component;
    item.problem = problem;
    item.data = data;
    item.severity = severity;
    item.confidence = confidence;
    item.causes = causes;
    item.recommendation = recommendation;
    return item;
}

ScoreFactor factor(const QString &component,
                   const QString &reason,
                   int points,
                   ScoreEvidence evidence,
                   const QString &influence)
{
    ScoreFactor item;
    item.component = component;
    item.reason = reason;
    item.points = points;
    item.evidence = evidence;
    item.influence = influence;
    return item;
}

} // namespace

OverallAssessment HealthAnalyzer::analyze(
    const DiagnosticSession &session,
    const std::vector<std::unique_ptr<IDiagnosticModule>> &modules,
    DeviceType deviceType,
    const HardwareSnapshot &hardware) const
{
    OverallAssessment assessment;
    assessment.comparison = session.comparison();
    assessment.methodology = I18n::t(
        "Overall GOOD / MEDIUM / BAD is driven by the severity of confirmed problems, "
        "not by the number of minor notes or how complete the diagnostics are. "
        "INSUFFICIENT_DATA and NOT_TESTED are not faults and do not deduct points. "
        "Missing sensors the device does not expose and SMART under controller limits "
        "affect completeness, not defects. "
        "Gaming and office configurations are not compared to each other. "
        "Score is indicative: 100 minus 25 per confirmed critical fault, "
        "20 per manual BAD, 12 per confirmed note. "
        "A low score alone does not move the result to BAD.");

    int critical = 0;
    int warnings = 0;
    int userBad = 0;
    int userMedium = 0;
    int autoHealthResults = 0;

    auto addNonFault = [&](const QString &title, const QString &reason, bool notTested) {
        assessment.scoreBreakdown << factor(title,
                                            reason,
                                            0,
                                            ScoreEvidence::NotAFault,
                                            I18n::t("does not affect the overall score as a fault"));
        if (notTested) {
            assessment.untested << title;
        } else {
            assessment.insufficientItems << I18n::t("%1: %2", title, reason);
        }
    };

    for (const auto &module : modules) {
        if (module->checkKind() != CheckKind::Automatic) {
            continue;
        }
        if (!DeviceProfile::includeAutomatic(deviceType, module->id(), hardware)) {
            continue;
        }
        ++assessment.automaticTotal;
        const auto result = session.result(module->id());
        if (!result || result->status == HealthStatus::NotChecked) {
            addNonFault(module->title(),
                        I18n::t("Automatic check was not run"),
                        true);
            continue;
        }
        ++assessment.automaticChecked;

        switch (result->status) {
        case HealthStatus::Problem: {
            ++autoHealthResults;
            if (isBatteryWear(module->id())) {
                ++warnings;
                assessment.warnings << I18n::t("%1: %2", module->title(), result->headline);
                assessment.suspectedProblems << I18n::t("%1: %2", module->title(), result->headline);
                assessment.issues << finding(module->title(),
                                             result->headline,
                                             result->summary,
                                             IssueSeverity::Warning,
                                             I18n::t("Confirmed capacity calculation: wear, not controller failure"),
                                             result->details,
                                             result->recommendations.isEmpty()
                                                 ? I18n::t("Consider a possible battery replacement.")
                                                 : result->recommendations.first());
                assessment.scoreBreakdown << factor(module->title(),
                                                    result->headline,
                                                    -12,
                                                    ScoreEvidence::Confirmed,
                                                    I18n::t("note, not a critical fault"));
            } else {
                ++critical;
                assessment.confirmedProblems << I18n::t("%1: %2", module->title(), result->headline);
                assessment.issues << finding(module->title(),
                                             result->headline,
                                             result->summary,
                                             IssueSeverity::Critical,
                                             I18n::t("High: system or calculated data"),
                                             result->details,
                                             result->recommendations.isEmpty()
                                                 ? I18n::t("Resolve this issue before you buy.")
                                                 : result->recommendations.first());
                assessment.scoreBreakdown << factor(module->title(),
                                                    result->headline,
                                                    -25,
                                                    ScoreEvidence::Confirmed,
                                                    I18n::t("confirmed critical fault"));
            }
            break;
        }
        case HealthStatus::Error:
            addNonFault(module->title(),
                        result->headline.isEmpty()
                            ? I18n::t("Data collection error; this is not a verdict on hardware failure")
                            : result->headline,
                        false);
            break;
        case HealthStatus::Attention: {
            ++autoHealthResults;
            if (isIdentificationModule(module->id())) {
                assessment.scoreBreakdown << factor(module->title(),
                                                    result->headline,
                                                    0,
                                                    ScoreEvidence::NotAFault,
                                                    I18n::t("identification, not a health rating"));
                break;
            }
            ++warnings;
            assessment.warnings << I18n::t("%1: %2", module->title(), result->headline);
            assessment.suspectedProblems << I18n::t("%1: %2", module->title(), result->headline);
            assessment.issues << finding(module->title(),
                                         result->headline,
                                         result->summary,
                                         IssueSeverity::Warning,
                                         I18n::t("Medium: deviation or wear, not a proven failure"),
                                         result->summary,
                                         result->recommendations.isEmpty()
                                             ? I18n::t("Clarify this item before you buy.")
                                             : result->recommendations.first());
            assessment.scoreBreakdown << factor(module->title(),
                                                result->headline,
                                                -12,
                                                ScoreEvidence::Confirmed,
                                                I18n::t("note"));
            break;
        }
        case HealthStatus::InsufficientData:
        case HealthStatus::ManualCheckRequired:
            addNonFault(module->title(),
                        result->headline.isEmpty()
                            ? I18n::t("Insufficient data or no supported sensor")
                            : result->headline,
                        false);
            break;
        case HealthStatus::Good:
            ++autoHealthResults;
            assessment.scoreBreakdown << factor(module->title(),
                                                result->headline.isEmpty()
                                                    ? I18n::t("Checked; no serious issues found")
                                                    : result->headline,
                                                0,
                                                ScoreEvidence::Confirmed,
                                                I18n::t("supports normal operation"));
            break;
        case HealthStatus::NotChecked:
            break;
        }
    }

    QVector<ManualTest> manuals;
    for (const ManualTest &test : ManualDiagnostics::allTests()) {
        if (DeviceProfile::includeManual(deviceType, test.id, hardware)) {
            manuals << test;
        }
    }
    assessment.manualTotal = manuals.size();
    assessment.interactiveTotal = manuals.size();
    for (const ManualTest &test : manuals) {
        const auto result = session.result(test.id);
        if (!result || result->status == HealthStatus::NotChecked
            || result->manualGrade == ManualGrade::NotTested) {
            addNonFault(test.title,
                        I18n::t("Manual check was not run (NOT_TESTED)"),
                        true);
            continue;
        }
        ++assessment.manualChecked;
        ++assessment.interactiveChecked;
        if (result->manualGrade == ManualGrade::Bad || result->status == HealthStatus::Problem) {
            ++userBad;
            assessment.confirmedProblems << I18n::t("%1 (manual BAD): %2", test.title, result->headline);
            assessment.issues << finding(test.title,
                                         result->headline,
                                         result->summary,
                                         IssueSeverity::Critical,
                                         I18n::t("Subjective user rating, not automatic diagnostics"),
                                         result->userNotes,
                                         I18n::t("Verify this defect in person before you buy."));
            assessment.scoreBreakdown << factor(test.title,
                                                result->headline,
                                                -20,
                                                ScoreEvidence::Confirmed,
                                                I18n::t("user confirmed a fault"));
        } else if (result->manualGrade == ManualGrade::Medium || result->status == HealthStatus::Attention) {
            ++userMedium;
            ++warnings;
            assessment.warnings << I18n::t("%1 (manual MEDIUM): %2", test.title, result->headline);
            assessment.suspectedProblems << I18n::t("%1: %2", test.title, result->headline);
            assessment.scoreBreakdown << factor(test.title,
                                                result->headline,
                                                -12,
                                                ScoreEvidence::Suspected,
                                                I18n::t("manual note"));
        } else {
            assessment.scoreBreakdown << factor(test.title,
                                                result->headline,
                                                0,
                                                ScoreEvidence::Suspected,
                                                I18n::t("subjective inspection without notes"));
        }
    }

    if (assessment.comparison.hasMismatch) {
        ++warnings;
        assessment.warnings << I18n::t("LISTING AND ACTUAL COMPONENTS DO NOT MATCH");
        assessment.suspectedProblems << I18n::t("Listed specification mismatch");
        assessment.recommendations << I18n::t(
            "Specification mismatch is a separate category. It is not the same as a hardware fault.");
        assessment.scoreBreakdown << factor(I18n::t("Listed specs"),
                                            I18n::t("Claimed and actual specifications do not match"),
                                            -12,
                                            ScoreEvidence::Confirmed,
                                            I18n::t("specification note, not hardware failure"));
        for (const ComparisonItem &item : assessment.comparison.items) {
            if (item.outcome == ComparisonOutcome::Mismatch) {
                assessment.issues << finding(item.field,
                                             I18n::t("Listed specification mismatch"),
                                             I18n::t("Claimed: %1. Detected: %2. %3")
                                                 .arg(item.claimed, item.detected, item.difference),
                                             IssueSeverity::Warning,
                                             I18n::t("High confidence for this field"),
                                             item.whyImportant,
                                             item.recommendation);
            } else if (item.outcome == ComparisonOutcome::CouldNotVerify) {
                assessment.insufficientItems << I18n::t("%1: could not verify against listing").arg(item.field);
            }
        }
    }

    const int total = assessment.automaticTotal + assessment.manualTotal;
    const int checked = assessment.automaticChecked + assessment.manualChecked;
    assessment.coveragePercent = total > 0 ? qBound(0, (checked * 100) / total, 100) : 0;
    assessment.completenessPercent = assessment.coveragePercent;
    assessment.score = 100 - 25 * critical - 20 * userBad - 12 * warnings;
    assessment.score = qBound(0, assessment.score, 100);

    if (critical > 0 || userBad > 0) {
        assessment.verdict = OverallVerdict::Bad;
        assessment.headline = I18n::t("Bad");
        QStringList parts;
        if (critical > 0) {
            parts << I18n::t("serious automatic faults were confirmed (%1)",
                             assessment.confirmedProblems.mid(0, 4).join(QStringLiteral("; ")));
        }
        if (userBad > 0) {
            parts << I18n::t("user reported a fault in manual checks");
        }
        assessment.summary = I18n::t("Result is BAD because %1.", parts.join(QStringLiteral("; ")));
        assessment.verdictReasons << assessment.summary;
    } else if (autoHealthResults == 0 && assessment.automaticChecked == 0) {
        assessment.verdict = OverallVerdict::Medium;
        assessment.headline = I18n::t("Medium");
        assessment.summary = I18n::t(
            "Automatic checks have not produced results yet. That is not a fault, "
            "but GOOD cannot be assigned reliably.");
        assessment.verdictReasons << assessment.summary;
    } else if (warnings > 0 || userMedium > 0 || assessment.comparison.hasMismatch) {
        assessment.verdict = OverallVerdict::Medium;
        assessment.headline = I18n::t("Medium");
        QStringList parts;
        if (warnings > 0 || userMedium > 0) {
            parts << I18n::t("there are confirmed notes or wear");
        }
        if (assessment.comparison.hasMismatch) {
            parts << I18n::t("specification does not match the listing");
        }
        assessment.summary = I18n::t(
            "Result is MEDIUM because %1. Multiple minor notes are not treated as a critical failure.")
                                 .arg(parts.join(QStringLiteral("; ")));
        assessment.verdictReasons << assessment.summary;
    } else {
        assessment.verdict = OverallVerdict::Good;
        assessment.headline = I18n::t("Good");
        assessment.summary = I18n::t(
            "Result is GOOD because no serious faults were found on checked components. "
            "Untested items and missing optional data are not treated as faults.");
        assessment.verdictReasons << assessment.summary;
    }

    if (critical == 0 && userBad == 0) {
        assessment.verdictReasons << I18n::t("No confirmed critical faults.");
    }
    if (!assessment.insufficientItems.isEmpty()) {
        assessment.verdictReasons << I18n::t(
            "Missing data (%1) did not lower the score as a fault.")
                                         .arg(assessment.insufficientItems.size());
    }
    if (!assessment.untested.isEmpty()) {
        assessment.verdictReasons << I18n::t(
            "Untested items (%1) are not treated as defects.")
                                         .arg(assessment.untested.size());
    }
    assessment.verdictReasons << I18n::t("Points deducted: %1. Final score: %2 / 100.")
                                     .arg(100 - assessment.score)
                                     .arg(assessment.score);

    if (!assessment.untested.isEmpty()) {
        assessment.recommendations << I18n::t("Untested items (not a fault): %1.",
                                              assessment.untested.mid(0, 8).join(QStringLiteral(", ")));
    }
    if (!assessment.insufficientItems.isEmpty()) {
        assessment.recommendations << I18n::t(
            "Insufficient data for: %1. This is not an automatic BAD.",
            assessment.insufficientItems.mid(0, 6).join(QStringLiteral("; ")));
    }
    assessment.recommendations << I18n::t(
        "The app does not determine whether the laptop is new or used, and does not replace a teardown.");

    return assessment;
}

} // namespace lc