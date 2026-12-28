#include "PhysicalInspection/PhysicalInspection.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide PortInspection::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Ports and connectors");
    guide.whatBody = I18n::t(
        "Ports connect charger, USB drives, monitor, headphones, and network. A loose or dead port limits the laptop.");
    guide.whyBody = I18n::t(
        "Ports suffer in transit. A connector can look fine outside but not pass data or power.");
    guide.howSteps = {
        I18n::t("Inspect each port: bent pins, play, burn marks."),
        I18n::t("Plug a USB stick into each USB port and confirm Windows sees it."),
        I18n::t("If USB-C is present, test charging and data if the seller allows."),
        I18n::t("Connect a monitor or TV via HDMI/DisplayPort if you have a cable."),
        I18n::t("Plug headphones into the audio jack and check sound."),
        I18n::t("Test card reader or Ethernet if present."),
        I18n::t("Mark each port: working, not checked, or problem.")
    };
    guide.criteria = {
        {I18n::t("All available ports checked and work"), I18n::t("Good result."), HealthStatus::Good},
        {I18n::t("Some ports not checked"), I18n::t("Insufficient data for those connectors."), HealthStatus::Attention},
        {I18n::t("Port broken or damaged"), I18n::t("Problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t("An unchecked port cannot be considered working. Mark only what you actually plugged in.");
    guide.limitations = I18n::t("Without a cable and partner device a port cannot be tested. The app does not simulate connection.");
    guide.autoCollectHint = I18n::t("A typical port list is prepared for manual marks. The app does not know which ports are on a specific chassis.");
    guide.manualHint = I18n::t("Mark each port's state.");
    return guide;
}

DiagnosticSnapshot PortInspection::collectAutomatic()
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.automaticSucceeded = true;
    snapshot.mode = CollectionMode::Interactive;
    snapshot.automaticMessage = I18n::t("Mark ports after testing with a cable or device.");
    return snapshot;
}

DiagnosticResult PortInspection::analyze(const DiagnosticSnapshot &snapshot) const
{
    int ok = 0;
    int problem = 0;
    int skipped = 0;
    for (const Metric &item : snapshot.metrics) {
        if (!item.key.startsWith(QStringLiteral("port."))) {
            continue;
        }
        if (item.value == I18n::t("OK") || item.value == QStringLiteral("OK")
            || item.value == QStringLiteral("Исправен")) {
            ++ok;
        } else if (item.value == I18n::t("Issue") || item.value == QStringLiteral("Issue")
                   || item.value == QStringLiteral("Проблема")) {
            ++problem;
        } else {
            ++skipped;
        }
    }

    DiagnosticSnapshot enriched = snapshot;
    enriched.metrics << metric(QStringLiteral("ports.ok"), I18n::t("Working"), QString::number(ok), {}, QStringLiteral("manual"));
    enriched.metrics << metric(QStringLiteral("ports.problem"), I18n::t("Problems"), QString::number(problem), {}, QStringLiteral("manual"));
    enriched.metrics << metric(QStringLiteral("ports.skipped"), I18n::t("Not checked"), QString::number(skipped), {}, QStringLiteral("manual"));

    if (problem > 0) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Faulty ports noted"),
                          I18n::t("Ports marked with problems: %1. Unchecked ports are not considered working.", QString::number(problem)),
                          enriched);
    }
    if (ok > 0 && skipped == 0) {
        return makeResult(HealthStatus::Good,
                          I18n::t("Marked ports work"),
                          I18n::t("All marked ports are listed as working. This is a manual check."),
                          enriched);
    }
    if (ok > 0) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("Ports checked partially"),
                          I18n::t("Working: %1. Not checked: %2.", QString::number(ok), QString::number(skipped)),
                          enriched);
    }
    return makeResult(HealthStatus::InsufficientData,
                      I18n::t("Ports not checked"),
                      I18n::t("No marks from real connector testing."),
                      enriched);
}

DiagnosticGuide PhysicalInspection::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Laptop chassis");
    guide.whatBody = I18n::t(
        "The chassis protects internals. Cracks, hinge play, and opening marks may indicate drops, repair, or tired hinges.");
    guide.whyBody = I18n::t(
        "Even with good Windows tests, damaged hinges and lid hurt reliability. Visible only on inspection.");
    guide.howSteps = {
        I18n::t("Inspect lid and bottom panel in good light."),
        I18n::t("Open and close the lid slowly. Hinges should not crunch or wobble heavily."),
        I18n::t("Check that the lid holds angle and does not gap from the body."),
        I18n::t("Check corners: chips and cracks often follow drops."),
        I18n::t("Look at screws: stripped heads and mixed screws may suggest opening but do not alone prove repair."),
        I18n::t("Check rubber feet, vent grilles, and excessive chassis flex."),
        I18n::t("Record all remarks. Do not call it \"new\" or \"used\" from appearance alone.")
    };
    guide.criteria = {
        {I18n::t("No cracks, hinges hold the lid"), I18n::t("Good external condition on inspection."), HealthStatus::Good},
        {I18n::t("Scratches, wear without play"), I18n::t("Signs of use. Not a technical fault by itself."), HealthStatus::Attention},
        {I18n::t("Cracks, broken hinges, chassis play"), I18n::t("Physical condition problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "The app separates technical state and signs of use. "
        "History and repair cannot be proven without documents and inspection.");
    guide.limitations = I18n::t("External inspection is subjective. Scratches are not hidden repair; a tidy shell does not prove no repair.");
    guide.autoCollectHint = I18n::t("Chassis is not assessed automatically. Your inspection is required.");
    guide.manualHint = I18n::t("Mark hinge, lid, and body condition, then add notes.");
    return guide;
}

DiagnosticSnapshot PhysicalInspection::collectAutomatic()
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.automaticSucceeded = true;
    snapshot.mode = CollectionMode::Manual;
    snapshot.automaticMessage = I18n::t("Inspect the chassis and mark the result. No automatic cosmetic scoring.");
    return snapshot;
}

DiagnosticResult PhysicalInspection::analyze(const DiagnosticSnapshot &snapshot) const
{
    const QString verdict = (snapshot.manualSummary + snapshot.userNotes).toLower();
    if (verdict.contains(QStringLiteral("трещин")) || verdict.contains(QStringLiteral("сломан"))
        || verdict.contains(QStringLiteral("люфт")) || verdict.contains(QStringLiteral("проблем"))) {
        auto result = makeResult(HealthStatus::Problem,
                                 I18n::t("Chassis damage noted"),
                                 I18n::t("Inspection notes cracks, play, or breakage. Physical signs, not full laptop history."),
                                 snapshot);
        result.recommendations << I18n::t("Photograph damage and ask whether it affects hinges and lid.");
        return result;
    }
    if (verdict.contains(QStringLiteral("царап")) || verdict.contains(QStringLiteral("потёрт"))
        || verdict.contains(QStringLiteral("вниман")) || verdict.contains(QStringLiteral("эксплуатац"))) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("Signs of use"),
                          I18n::t("Cosmetic or other remarks recorded. This does not technically label the laptop new or used."),
                          snapshot);
    }
    if (verdict.contains(QStringLiteral("хорош")) || verdict.contains(QStringLiteral("дефектов нет"))) {
        return makeResult(HealthStatus::Good,
                          I18n::t("No obvious damage on inspection"),
                          I18n::t("Your inspection found an intact-looking chassis. This does not prove the laptop is new."),
                          snapshot);
    }
    return makeResult(HealthStatus::InsufficientData,
                      I18n::t("Chassis inspection not finished"),
                      I18n::t("Without inspection marks, physical condition is not scored."),
                      snapshot);
}

} // namespace lc