#include "ReportGenerator/ReportGenerator.h"
#include "BatteryDiagnostics/BatteryHealth.h"
#include "DiagnosticEngine/DeviceProfile.h"
#include "ManualDiagnostics/ManualDiagnostics.h"

#include <QPageSize>
#include <QPdfWriter>
#include <QTextDocument>

#include "i18n/I18n.h"

namespace lc {
namespace {

QString escape(const QString &value)
{
    return value.toHtmlEscaped();
}

} // namespace

QString ReportGenerator::buildHtml(const DiagnosticSession &session, const QStringList &moduleOrder) const
{
    const HardwareSnapshot hardware = session.hardware();
    QString html;
    html += QStringLiteral("<html><head><meta charset='utf-8'><style>"
                           "body{font-family:'Segoe UI',sans-serif;color:#E8EDF5;background:#10141B;}"
                           "h1{font-size:22px;color:#F4F7FB;} h2{font-size:16px;margin-top:22px;color:#8CB4FF;}"
                           ".muted{color:#93A0B3;} .card{border:1px solid #2A3344;background:#181D27;padding:12px;margin:8px 0;border-radius:12px;}"
                           "</style></head><body>");
    html += QStringLiteral("<h1>%1</h1>").arg(escape(I18n::t("LaptopCheck — inspection report")));
    html += QStringLiteral("<p class='muted'>%1</p>")
                .arg(escape(I18n::t("Date: %1").arg(session.startedAt().toString(QStringLiteral("dd.MM.yyyy HH:mm")))));
    html += QStringLiteral("<div class='card'><b>%1</b> %2 %3<br><b>%4</b> %5<br><b>%6</b> %7</div>")
                .arg(escape(I18n::t("Model:")),
                     escape(hardware.manufacturer),
                     escape(hardware.model),
                     escape(I18n::t("Serial number:")),
                     escape(hardware.serialNumber.isEmpty() ? I18n::t("no data") : hardware.serialNumber),
                     escape(I18n::t("OS:")),
                     escape(hardware.osName));

    html += QStringLiteral("<h2>%1</h2>").arg(escape(I18n::t("Overall result")));
    if (session.hasAssessment()) {
        const OverallAssessment assessment = session.assessment();
        html += QStringLiteral("<p><b>%1</b> • %2 %3 • %4 %5%<br>%6</p>")
                    .arg(escape(overallVerdictLabel(assessment.verdict)),
                         escape(I18n::t("score")),
                         QString::number(assessment.score),
                         escape(I18n::t("coverage")),
                         QString::number(assessment.coveragePercent),
                         escape(assessment.summary));
        html += QStringLiteral("<p class='muted'>%1</p>").arg(escape(assessment.methodology));
        if (!assessment.verdictReasons.isEmpty()) {
            html += QStringLiteral("<div class='card'><b>%1</b><ul>")
                        .arg(escape(I18n::t("Why this rating was given")));
            for (const QString &reason : assessment.verdictReasons) {
                html += QStringLiteral("<li>%1</li>").arg(escape(reason));
            }
            html += QStringLiteral("</ul></div>");
        }
        if (!assessment.confirmedProblems.isEmpty()) {
            html += QStringLiteral("<div class='card'><b>%1</b><ul>").arg(escape(I18n::t("Confirmed problems")));
            for (const QString &item : assessment.confirmedProblems) {
                html += QStringLiteral("<li>%1</li>").arg(escape(item));
            }
            html += QStringLiteral("</ul></div>");
        }
        if (!assessment.suspectedProblems.isEmpty()) {
            html += QStringLiteral("<div class='card'><b>%1</b><ul>").arg(escape(I18n::t("Suspected notes")));
            for (const QString &item : assessment.suspectedProblems) {
                html += QStringLiteral("<li>%1</li>").arg(escape(item));
            }
            html += QStringLiteral("</ul></div>");
        }
        if (!assessment.scoreBreakdown.isEmpty()) {
            html += QStringLiteral("<div class='card'><b>%1</b><ul>").arg(escape(I18n::t("Score breakdown")));
            for (const ScoreFactor &item : assessment.scoreBreakdown) {
                html += QStringLiteral("<li>%1 — %2 (%3, %4%5)</li>")
                            .arg(escape(item.component),
                                 escape(item.reason),
                                 escape(scoreEvidenceLabel(item.evidence)),
                                 escape(item.influence),
                                 item.points < 0 ? I18n::t(", deducted %1").arg(-item.points) : QString());
            }
            html += QStringLiteral("</ul><p>%1</p></div>")
                        .arg(escape(I18n::t("Final score: %1 / 100").arg(assessment.score)));
        }
        if (!assessment.insufficientItems.isEmpty()) {
            html += QStringLiteral("<div class='card'><b>%1</b><ul>")
                        .arg(escape(I18n::t("Insufficient data (not a fault)")));
            for (const QString &item : assessment.insufficientItems) {
                html += QStringLiteral("<li>%1</li>").arg(escape(item));
            }
            html += QStringLiteral("</ul></div>");
        }
        if (!assessment.untested.isEmpty()) {
            html += QStringLiteral("<div class='card'><b>%1</b><ul>")
                        .arg(escape(I18n::t("Not checked (not a fault)")));
            for (const QString &item : assessment.untested) {
                html += QStringLiteral("<li>%1</li>").arg(escape(item));
            }
            html += QStringLiteral("</ul></div>");
        }
        if (assessment.comparison.hasMismatch) {
            html += QStringLiteral("<div class='card'><b>%1</b>")
                        .arg(escape(I18n::t("LISTING AND ACTUAL COMPONENTS DO NOT MATCH")));
            for (const ComparisonItem &item : assessment.comparison.items) {
                if (item.outcome != ComparisonOutcome::Mismatch) {
                    continue;
                }
                html += QStringLiteral("<p><b>%1</b><br>%2 %3<br>%4 %5<br>%6<br>%7</p>")
                            .arg(escape(item.field),
                                 escape(I18n::t("Claimed:")), escape(item.claimed),
                                 escape(I18n::t("Detected:")), escape(item.detected),
                                 escape(item.difference),
                                 escape(item.recommendation));
            }
            html += QStringLiteral("<p class='muted'>%1</p></div>")
                        .arg(escape(I18n::t("Specification mismatch is not the same as a hardware fault.")));
        }
    } else {
        html += QStringLiteral("<p><b>%1</b><br>%2</p>")
                    .arg(escape(healthStatusLabel(session.overallTechnicalStatus())),
                         escape(session.overallTechnicalSummary()));
    }
    html += QStringLiteral("<p class='muted'>%1</p>")
                .arg(escape(I18n::t("Technical tests alone do not prove the laptop is new or used. "
                                    "Usage and repair history without evidence is not determined.")));

    if (DeviceProfile::includeAutomatic(session.deviceType(), QStringLiteral("battery"), hardware)
        || hardware.battery.present) {
    html += QStringLiteral("<h2>%1</h2>").arg(escape(I18n::t("Battery")));
    html += QStringLiteral("<p>%1</p>")
                .arg(escape(formatBatteryCardText(hardware.battery)).replace(QLatin1Char('\n'), QStringLiteral("<br>")));
    html += QStringLiteral("<p>%1<br>%2 %3<br>%4 %5<br>"
                           "powercfg Design: %6<br>powercfg Full: %7<br>%8</p>")
                .arg(escape(I18n::t("Wear formula: (1 − Full Charge Capacity / Design Capacity) × 100")),
                     escape(I18n::t("Design source:")),
                     escape(hardware.battery.designCapacitySource.isEmpty()
                                ? I18n::t("none")
                                : hardware.battery.designCapacitySource),
                     escape(I18n::t("Full charge source:")),
                     escape(hardware.battery.fullChargeCapacitySource.isEmpty()
                                ? I18n::t("none")
                                : hardware.battery.fullChargeCapacitySource),
                     hardware.battery.powercfgDesignCapacityMWh
                         ? QString::number(*hardware.battery.powercfgDesignCapacityMWh)
                         : I18n::t("none"),
                     hardware.battery.powercfgFullChargeCapacityMWh
                         ? QString::number(*hardware.battery.powercfgFullChargeCapacityMWh)
                         : I18n::t("none"),
                     escape(I18n::t("powercfg /batteryreport may not include charge limit.")));
    }

    html += QStringLiteral("<h2>%1</h2>").arg(escape(I18n::t("Storage")));
    if (hardware.disks.isEmpty()) {
        html += QStringLiteral("<p>%1</p>").arg(escape(I18n::t("No storage information was received.")));
    } else {
        for (const DiskSnapshot &disk : hardware.disks) {
            html += QStringLiteral("<p><b>%1</b> — %2")
                        .arg(escape(disk.model), escape(formatBytes(disk.sizeBytes)));
            if (!disk.mediaKind.isEmpty()) {
                html += QStringLiteral(" (%1)").arg(escape(disk.mediaKind));
            }
            if (disk.freeBytes) {
                html += QStringLiteral("<br>%1 %2").arg(escape(I18n::t("Free:")), escape(formatBytes(*disk.freeBytes)));
            }
            if (!disk.healthText.isEmpty()) {
                html += QStringLiteral("<br>%1 %2").arg(escape(I18n::t("Windows health:")), escape(disk.healthText));
            }
            if (disk.wearPercent) {
                html += QStringLiteral("<br>%1 %2%").arg(escape(I18n::t("Wear:")), QString::number(*disk.wearPercent));
            }
            if (disk.predictFailure) {
                html += QStringLiteral("<br>PredictFailure: %1")
                            .arg(*disk.predictFailure ? I18n::t("yes") : I18n::t("no"));
            }
            for (const QString &note : disk.smartNotes) {
                html += QStringLiteral("<br>%1").arg(escape(note));
            }
            html += QStringLiteral("</p>");
        }
        html += QStringLiteral("<p class='muted'>%1</p>")
                    .arg(escape(I18n::t("Missing SMART data does not mean the drive is healthy.")));
    }

    html += QStringLiteral("<h2>%1</h2>").arg(escape(I18n::t("Automatic checks")));
    for (const QString &id : moduleOrder) {
        if (!DeviceProfile::includeAutomatic(session.deviceType(), id, hardware)) {
            continue;
        }
        if (!ManualDiagnostics::testById(id).id.isEmpty()
            || id == QStringLiteral("audio") || id == QStringLiteral("camera")) {
            continue;
        }
        const auto result = session.result(id);
        html += QStringLiteral("<div class='card'>");
        if (!result) {
            html += QStringLiteral("<b>%1</b><br>%2 %3")
                        .arg(escape(id),
                             escape(I18n::t("Not checked.")),
                             escape(I18n::t("Type: %1").arg(checkKindLabel(CheckKind::Automatic))));
        } else {
            html += QStringLiteral("<b>%1</b> — %2<br>%3 %4%5<br>%6<br>%7")
                        .arg(escape(result->moduleTitle),
                             escape(healthStatusLabel(result->status)),
                             escape(I18n::t("Type:")),
                             escape(checkKindLabel(result->checkKind)),
                             result->userAssessed ? escape(I18n::t(" • subjective user assessment")) : QString(),
                             escape(result->headline),
                             escape(result->summary));
            if (result->demonstration) {
                html += QStringLiteral("<br><i>%1</i>")
                            .arg(escape(I18n::t("This section ran in wizard demonstration mode.")));
            }
            if (!result->userNotes.isEmpty()) {
                html += QStringLiteral("<br>%1 %2").arg(escape(I18n::t("Notes:")), escape(result->userNotes));
            }
            html += QStringLiteral("<details><summary>%1</summary>"
                                   "<p class='muted'>%2 %3<br>%4 %5<br>%6 %7<br>%8 %9</p>")
                        .arg(escape(I18n::t("Raw data")),
                             escape(I18n::t("Collection status:")),
                             escape(result->collectionAttempted
                                        ? (result->collectionSucceeded
                                               ? I18n::t("automatic collection completed")
                                               : I18n::t("automatic collection with gaps"))
                                        : I18n::t("not performed")),
                             escape(I18n::t("Time:")),
                             escape(result->completedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))),
                             escape(I18n::t("Analysis method:")),
                             escape(result->analysisMethod),
                             escape(I18n::t("Status reason:")),
                             escape(result->statusReason));
            if (result->metrics.isEmpty()) {
                html += QStringLiteral("<p>%1</p>").arg(escape(I18n::t("Collected values: none. Gaps are not invented.")));
            } else {
                html += QStringLiteral("<ul>");
                for (const Metric &item : result->metrics) {
                    html += QStringLiteral("<li>%1 = %2%3<br><span class='muted'>%4 %5; %6 %7</span></li>")
                                .arg(escape(item.label),
                                     escape(item.value),
                                     item.unit.isEmpty() ? QString() : QLatin1Char(' ') + escape(item.unit),
                                     escape(I18n::t("source:")),
                                     escape(item.source.isEmpty() ? I18n::t("unspecified") : item.source),
                                     escape(I18n::t("collection:")),
                                     escape(item.available ? I18n::t("success") : I18n::t("no data")));
                }
                html += QStringLiteral("</ul>");
            }
            html += QStringLiteral("</details>");
        }
        html += QStringLiteral("</div>");
    }

    html += QStringLiteral("<h2>%1</h2>").arg(escape(I18n::t("Manual checks")));
    html += QStringLiteral("<p class='muted'>%1</p>")
                .arg(escape(I18n::t("GOOD/MEDIUM/BAD ratings are set by the user. This is not the program's hardware verdict.")));
    for (const ManualTest &test : ManualDiagnostics::allTests()) {
        if (!DeviceProfile::includeManual(session.deviceType(), test.id, hardware)) {
            continue;
        }
        const auto result = session.result(test.id);
        html += QStringLiteral("<div class='card'><b>%1</b> — MANUAL")
                    .arg(escape(test.title));
        if (!result || result->status == HealthStatus::NotChecked) {
            html += QStringLiteral("<br>NOT TESTED. %1</div>")
                        .arg(escape(I18n::t("Skipping is not a successful check.")));
            continue;
        }
        html += QStringLiteral("<br>%1 • %2<br>%3<br>%4")
                    .arg(escape(manualGradeLabel(result->manualGrade)),
                         escape(healthStatusLabel(result->status)),
                         escape(result->headline),
                         escape(result->summary));
        if (!result->userNotes.isEmpty()) {
            html += QStringLiteral("<br>%1 %2").arg(escape(I18n::t("Comment:")), escape(result->userNotes));
        }
        html += QStringLiteral("</div>");
    }

    html += QStringLiteral("<h2>%1</h2>").arg(escape(I18n::t("User notes")));
    if (session.userNotes().isEmpty()) {
        html += QStringLiteral("<p>%1</p>").arg(escape(I18n::t("No notes.")));
    } else {
        html += QStringLiteral("<ul>");
        for (const QString &note : session.userNotes()) {
            html += QStringLiteral("<li>%1</li>").arg(escape(note));
        }
        html += QStringLiteral("</ul>");
    }

    html += QStringLiteral("<h2>%1</h2><ul>")
                .arg(escape(I18n::t("Recommendations before purchase")));
    html += QStringLiteral("<li>%1</li>").arg(escape(I18n::t("Compare model, serial number, and specs with the listing and label.")));
    html += QStringLiteral("<li>%1</li>").arg(escape(I18n::t("Do not assume a component is healthy when a check returned no data.")));
    html += QStringLiteral("<li>%1</li>").arg(escape(I18n::t("Ask for repair documentation if the chassis or BIOS raises questions.")));
    html += QStringLiteral("<li>%1</li>").arg(escape(I18n::t("Separately judge signs of use and overall technical condition.")));
    html += QStringLiteral("</ul>");
    html += QStringLiteral("</body></html>");
    return html;
}

bool ReportGenerator::savePdf(const QString &filePath,
                              const DiagnosticSession &session,
                              const QStringList &moduleOrder,
                              QString *error) const
{
    QPdfWriter writer(filePath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setTitle(QStringLiteral("LaptopCheck report"));
    writer.setResolution(96);

    QTextDocument document;
    document.setHtml(buildHtml(session, moduleOrder));
    document.print(&writer);

    if (error != nullptr) {
        error->clear();
    }
    return true;
}

} // namespace lc