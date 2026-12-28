#include "UI/pages/ReportPage.h"
#include "BatteryDiagnostics/BatteryHealth.h"
#include "ManualDiagnostics/ManualDiagnostics.h"
#include "i18n/I18n.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QToolButton>
#include <QVBoxLayout>

namespace lc {
namespace {

QString verdictColor(OverallVerdict verdict)
{
    switch (verdict) {
    case OverallVerdict::Good:
        return QStringLiteral("#5EE0A8");
    case OverallVerdict::Medium:
        return QStringLiteral("#F5C15A");
    case OverallVerdict::Bad:
        return QStringLiteral("#FF7A90");
    }
    return QStringLiteral("#8CB4FF");
}

} // namespace

ReportPage::ReportPage(DiagnosticEngine *engine, AppSettings *settings, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
    , m_settings(settings)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("Back to sections"));
    auto *title = new QLabel(I18n::t("Final report"));
    title->setObjectName(QStringLiteral("PageTitle"));
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(title, 1);

    auto *actions = new QHBoxLayout;
    auto *rescan = new QPushButton(I18n::t("Rescan"));
    auto *details = new QPushButton(I18n::t("More about issues"));
    auto *save = new QPushButton(I18n::t("Save report"));
    auto *pdf = new QPushButton(I18n::t("Export PDF"));
    pdf->setObjectName(QStringLiteral("Primary"));
    actions->addWidget(rescan);
    actions->addWidget(details);
    actions->addWidget(save);
    actions->addWidget(pdf);
    actions->addStretch();

    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    auto *host = new QWidget;
    m_content = new QVBoxLayout(host);
    m_content->setSpacing(12);
    m_content->addStretch();
    m_scroll->setWidget(host);

    root->addLayout(header);
    root->addLayout(actions);
    root->addWidget(m_scroll, 1);

    connect(back, &QPushButton::clicked, this, &ReportPage::sectionsRequested);
    connect(rescan, &QPushButton::clicked, this, &ReportPage::rescanRequested);
    connect(details, &QPushButton::clicked, this, [this]() {
        if (m_issuesAnchor != nullptr) {
            m_scroll->ensureWidgetVisible(m_issuesAnchor);
        }
    });
    connect(save, &QPushButton::clicked, this, &ReportPage::saveHtml);
    connect(pdf, &QPushButton::clicked, this, &ReportPage::savePdf);
}

QWidget *ReportPage::makeCard(const QString &title, const QString &body, const QString &accent)
{
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("Card"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    auto *heading = new QLabel(title);
    heading->setStyleSheet(QStringLiteral("font-size:16px; font-weight:650;%1")
                               .arg(accent.isEmpty() ? QString() : QStringLiteral(" color:%1;").arg(accent)));
    heading->setWordWrap(true);
    auto *text = new QLabel(body);
    text->setObjectName(QStringLiteral("Muted"));
    text->setWordWrap(true);
    text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(heading);
    layout->addWidget(text);
    return card;
}

void ReportPage::refresh()
{
    while (m_content->count() > 1) {
        QLayoutItem *item = m_content->takeAt(0);
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_issuesAnchor = nullptr;

    if (!m_engine->session().hardware().collected) {
        m_engine->refreshHardware();
    }
    if (!m_engine->session().hasAssessment()) {
        m_engine->reassess();
    }
    const DiagnosticSession &session = m_engine->session();
    OverallAssessment assessment = session.assessment();

    auto *verdict = new QLabel(I18n::t("Overall result: %1").arg(overallVerdictLabel(assessment.verdict)));
    verdict->setStyleSheet(QStringLiteral("font-size:28px; font-weight:700; color:%1;")
                               .arg(verdictColor(assessment.verdict)));
    verdict->setWordWrap(true);
    m_content->insertWidget(m_content->count() - 1, verdict);
    m_content->insertWidget(m_content->count() - 1,
                            makeCard(assessment.headline.isEmpty() ? overallVerdictLabel(assessment.verdict)
                                                                   : assessment.headline,
                                     assessment.summary + QStringLiteral("\n\n") + overallVerdictHint(assessment.verdict)));

    const QString stats = I18n::t(
        "Condition score: %1 / 100\nDiagnostics completeness: %2% (separate from condition score)\n"
        "Automatic checks: %3 of %4\nManual checks: %5 of %6")
                              .arg(assessment.score)
                              .arg(assessment.completenessPercent > 0 ? assessment.completenessPercent
                                                                     : assessment.coveragePercent)
                              .arg(assessment.automaticChecked)
                              .arg(assessment.automaticTotal)
                              .arg(assessment.manualChecked)
                              .arg(assessment.manualTotal);
    m_content->insertWidget(m_content->count() - 1,
                            makeCard(I18n::t("Diagnostics completeness"), stats + QStringLiteral("\n\n") + assessment.methodology));

    QString reasons = assessment.verdictReasons.join(QStringLiteral("\n"));
    if (reasons.isEmpty()) {
        reasons = assessment.summary;
    }
    if (!assessment.confirmedProblems.isEmpty()) {
        reasons += I18n::t("\n\nConfirmed issues:\n• %1")
                       .arg(assessment.confirmedProblems.join(QStringLiteral("\n• ")));
    } else {
        reasons += I18n::t("\n\nNo confirmed critical faults.");
    }
    if (!assessment.suspectedProblems.isEmpty()) {
        reasons += I18n::t("\n\nSuspected notes / wear:\n• %1")
                       .arg(assessment.suspectedProblems.join(QStringLiteral("\n• ")));
    }
    m_content->insertWidget(m_content->count() - 1,
                            makeCard(I18n::t("Why this grade was assigned"), reasons));

    if (!assessment.scoreBreakdown.isEmpty()) {
        QString breakdown;
        int deducted = 0;
        for (const ScoreFactor &item : assessment.scoreBreakdown) {
            if (item.points < 0) {
                deducted += -item.points;
            }
            breakdown += I18n::t("• %1: %2\n  %3, impact: %4%5\n")
                             .arg(item.component,
                                  item.reason,
                                  scoreEvidenceLabel(item.evidence),
                                  item.influence,
                                  item.points < 0 ? I18n::t(", deducted %1").arg(-item.points) : QString());
        }
        breakdown += I18n::t("\nTotal points deducted: %1. Final: %2 / 100.")
                         .arg(deducted)
                         .arg(assessment.score);
        m_content->insertWidget(m_content->count() - 1,
                                makeCard(I18n::t("How points were added and removed"), breakdown));
    }

    if (assessment.comparison.hasMismatch) {
        QString mismatch = I18n::t("LISTING AND ACTUAL COMPONENTS DO NOT MATCH\n\n");
        for (const ComparisonItem &item : assessment.comparison.items) {
            if (item.outcome != ComparisonOutcome::Mismatch) {
                continue;
            }
            mismatch += I18n::t("• %1\n  Claimed: %2\n  Detected: %3\n  Difference: %4\n  Why it matters: %5\n  Recommendation: %6\n\n")
                            .arg(item.field, item.claimed, item.detected, item.difference, item.whyImportant, item.recommendation);
        }
        mismatch += I18n::t("A configuration mismatch is not a hardware fault by itself.");
        m_content->insertWidget(m_content->count() - 1,
                                makeCard(I18n::t("Configuration mismatch"), mismatch, QStringLiteral("#FF7A90")));
    } else if (!assessment.comparison.items.isEmpty()) {
        QString rows;
        for (const ComparisonItem &item : assessment.comparison.items) {
            rows += I18n::t("• %1 — %2 (claimed: %3; detected: %4)\n")
                        .arg(item.field, comparisonOutcomeLabel(item.outcome), item.claimed, item.detected);
        }
        m_content->insertWidget(m_content->count() - 1, makeCard(I18n::t("Comparison with listing"), rows));
    }

    auto *issuesHost = new QWidget;
    m_issuesAnchor = issuesHost;
    auto *issuesLayout = new QVBoxLayout(issuesHost);
    issuesLayout->setContentsMargins(0, 0, 0, 0);
    if (assessment.issues.isEmpty()) {
        issuesLayout->addWidget(makeCard(I18n::t("Detected faults"),
                                         I18n::t("No confirmed critical faults in automatic checks. "
                                                 "This does not mean unchecked parts are healthy.")));
    } else {
        for (const IssueFinding &issue : assessment.issues) {
            const QString body = I18n::t(
                "Component: %1\nIssue: %2\nData: %3\nSeverity: %4\nConfidence: %5\n"
                "Possible causes: %6\nRecommendation: %7")
                                     .arg(issue.component,
                                          issue.problem,
                                          issue.data,
                                          issueSeverityLabel(issue.severity),
                                          issue.confidence,
                                          issue.causes,
                                          issue.recommendation);
            issuesLayout->addWidget(makeCard(issue.problem, body,
                                             issue.severity == IssueSeverity::Critical ? QStringLiteral("#FF7A90")
                                                                                       : QStringLiteral("#F5C15A")));
        }
    }
    m_content->insertWidget(m_content->count() - 1, issuesHost);

    const HardwareSnapshot hardware = session.hardware();
    QString batteryRaw = formatBatteryCardText(hardware.battery);
    batteryRaw += I18n::t(
        "\nWear formula: (1 − Full Charge Capacity / Design Capacity) × 100"
        "\nDesign source: %1"
        "\nFull charge source: %2"
        "\npowercfg design check: %3"
        "\npowercfg full check: %4"
        "\nCycles: %5"
        "\npowercfg /batteryreport does not include Charge Limit.")
                      .arg(hardware.battery.designCapacitySource.isEmpty()
                               ? I18n::t("unspecified")
                               : hardware.battery.designCapacitySource)
                      .arg(hardware.battery.fullChargeCapacitySource.isEmpty()
                               ? I18n::t("unspecified")
                               : hardware.battery.fullChargeCapacitySource)
                      .arg(hardware.battery.powercfgDesignCapacityMWh
                               ? QString::number(*hardware.battery.powercfgDesignCapacityMWh)
                               : I18n::t("no"))
                      .arg(hardware.battery.powercfgFullChargeCapacityMWh
                               ? QString::number(*hardware.battery.powercfgFullChargeCapacityMWh)
                               : I18n::t("no"))
                      .arg(hardware.battery.cycleCount ? QString::number(*hardware.battery.cycleCount)
                                                       : I18n::t("unavailable (0 is not shown)"));
    m_content->insertWidget(m_content->count() - 1,
                            makeCard(I18n::t("Battery"), batteryRaw));

    auto addResultCard = [&](const QString &title, const QString &kind, const std::optional<DiagnosticResult> &result) {
        auto *card = new QFrame;
        card->setObjectName(QStringLiteral("Card"));
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 14, 16, 14);
        const QString statusText = result ? healthStatusLabel(result->status)
                                          : healthStatusLabel(HealthStatus::NotChecked);
        auto *heading = new QLabel(QStringLiteral("%1 — %2  •  %3").arg(title, statusText, kind));
        heading->setStyleSheet(QStringLiteral("font-size:16px; font-weight:650;"));
        heading->setWordWrap(true);
        layout->addWidget(heading);
        auto *summary = new QLabel(result ? result->headline + QLatin1Char('\n') + result->summary
                                          : I18n::t("Check was not run. This is not a fault."));
        summary->setObjectName(QStringLiteral("Muted"));
        summary->setWordWrap(true);
        layout->addWidget(summary);

        auto *toggle = new QToolButton;
        toggle->setText(I18n::t("Raw data"));
        toggle->setCheckable(true);
        toggle->setToolButtonStyle(Qt::ToolButtonTextOnly);
        layout->addWidget(toggle);

        QString raw;
        if (!result) {
            raw = I18n::t("Collection status: not performed\nTime: —\nAnalysis method: not applied\n"
                          "Status reason: section was not part of a finished check or left for the wizard.");
        } else {
            QString collectionStatus = I18n::t("not performed");
            if (result->collectionAttempted) {
                collectionStatus = result->collectionSucceeded
                    ? I18n::t("auto collection done, system fields present")
                    : I18n::t("auto collection attempted, some fields unavailable");
            } else if (!result->metrics.isEmpty()) {
                collectionStatus = I18n::t("fields present (manual or mixed input)");
            }
            raw += I18n::t("Collection status: %1\n").arg(collectionStatus);
            raw += I18n::t("Collected at: %1\n")
                       .arg(result->completedAt.isValid()
                                ? result->completedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))
                                : I18n::t("no"));
            if (hardware.collectedAt.isValid()) {
                raw += I18n::t("Windows snapshot: %1\n")
                           .arg(hardware.collectedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss")));
            }
            raw += I18n::t("Analysis method: %1\n")
                       .arg(result->analysisMethod.isEmpty() ? I18n::t("see module criteria")
                                                             : result->analysisMethod);
            raw += I18n::t("Reason for status «%1»: %2\n\n")
                       .arg(healthStatusLabel(result->status),
                            result->statusReason.isEmpty() ? result->summary : result->statusReason);
            if (!result->findings.isEmpty()) {
                raw += I18n::t("Collection messages:\n%1\n\n").arg(result->findings.join(QLatin1Char('\n')));
            }
            if (result->metrics.isEmpty()) {
                raw += I18n::t("Collected values: none. Missing data is not filled with fake numbers.");
            } else {
                raw += I18n::t("Collected values:\n");
                for (const Metric &item : result->metrics) {
                    raw += I18n::t("• %1 = %2%3\n  source: %4; collection: %5\n")
                               .arg(item.label,
                                    item.value,
                                    item.unit.isEmpty() ? QString() : QLatin1Char(' ') + item.unit,
                                    item.source.isEmpty() ? I18n::t("unspecified") : item.source,
                                    item.available ? I18n::t("success") : I18n::t("no data"));
                }
            }
        }
        auto *rawLabel = new QLabel(raw);
        rawLabel->setObjectName(QStringLiteral("Muted"));
        rawLabel->setWordWrap(true);
        rawLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        rawLabel->setVisible(false);
        layout->addWidget(rawLabel);
        connect(toggle, &QToolButton::toggled, rawLabel, &QWidget::setVisible);
        m_content->insertWidget(m_content->count() - 1, card);
    };

    m_content->insertWidget(m_content->count() - 1,
                            makeCard(I18n::t("Automatic checks"),
                                     I18n::t("Data from Windows API, WMI, DXGI, and IOCTL. GOOD is not assigned here just for detecting a device.")));
    for (const auto &module : m_engine->registry().modules()) {
        if (module->checkKind() != CheckKind::Automatic) {
            continue;
        }
        if (!m_engine->moduleVisible(module->id())) {
            continue;
        }
        addResultCard(module->title(), QStringLiteral("AUTOMATIC"), session.result(module->id()));
    }
    m_content->insertWidget(m_content->count() - 1,
                            makeCard(I18n::t("Manual checks"),
                                     I18n::t("GOOD / MEDIUM / BAD grades are set by the user. This is subjective inspection, not the app's hardware verdict.")));
    for (const ManualTest &test : m_engine->visibleManualTests()) {
        addResultCard(test.title, QStringLiteral("MANUAL"), session.result(test.id));
    }

    if (!assessment.insufficientItems.isEmpty()) {
        m_content->insertWidget(m_content->count() - 1,
                                makeCard(I18n::t("Insufficient data (not a fault)"),
                                         assessment.insufficientItems.join(QStringLiteral("\n"))));
    }
    if (!assessment.untested.isEmpty()) {
        m_content->insertWidget(m_content->count() - 1,
                                makeCard(I18n::t("Untested components (not a fault)"),
                                         assessment.untested.join(QStringLiteral("\n"))));
    }
    if (!assessment.warnings.isEmpty()) {
        m_content->insertWidget(m_content->count() - 1,
                                makeCard(I18n::t("Warnings"), assessment.warnings.join(QStringLiteral("\n"))));
    }
    if (!assessment.recommendations.isEmpty()) {
        m_content->insertWidget(m_content->count() - 1,
                                makeCard(I18n::t("Recommendations"), assessment.recommendations.join(QStringLiteral("\n"))));
    }
}

void ReportPage::saveHtml()
{
    QDir().mkpath(m_settings->reportsDirectory());
    const QString path = m_settings->reportsDirectory()
        + QStringLiteral("/LaptopCheck-%1.html").arg(QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, QStringLiteral("LaptopCheck"), I18n::t("Could not save the HTML report."));
        return;
    }
    file.write(m_generator.buildHtml(m_engine->session(), m_engine->registry().ids()).toUtf8());
    QMessageBox::information(this, QStringLiteral("LaptopCheck"),
                             I18n::t("Report saved:\n%1").arg(path));
}

void ReportPage::savePdf()
{
    QDir().mkpath(m_settings->reportsDirectory());
    const QString path = m_settings->reportsDirectory()
        + QStringLiteral("/LaptopCheck-%1.pdf").arg(QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"));
    QString error;
    if (!m_generator.savePdf(path, m_engine->session(), m_engine->registry().ids(), &error)) {
        QMessageBox::warning(this, QStringLiteral("LaptopCheck"),
                             error.isEmpty() ? I18n::t("Could not save the PDF.") : error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("LaptopCheck"),
                             I18n::t("PDF saved:\n%1").arg(path));
}

} // namespace lc