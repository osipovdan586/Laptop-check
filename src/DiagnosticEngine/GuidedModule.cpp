#include "DiagnosticEngine/GuidedModule.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticSnapshot GuidedModule::collectAutomatic()
{
    return collectFromHardware({});
}

DiagnosticSnapshot GuidedModule::collectFromHardware(const HardwareSnapshot &)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.automaticSucceeded = false;
    snapshot.mode = CollectionMode::Manual;
    snapshot.automaticMessage = I18n::t(
        "Automatic collection is not run for this section. "
        "Manual or interactive checking is required. "
        "The program does not invent values.");
    return snapshot;
}

DiagnosticResult GuidedModule::analyze(const DiagnosticSnapshot &snapshot) const
{
    if (!snapshot.manualSummary.trimmed().isEmpty() || !snapshot.userNotes.trimmed().isEmpty()) {
        return makeResult(
            HealthStatus::Attention,
            I18n::t("Manual observations recorded"),
            I18n::t("No automatic verdict is available. Your notes were saved. "
                    "Compare them with the check criteria."),
            snapshot);
    }

    return makeResult(
        HealthStatus::InsufficientData,
        I18n::t("Insufficient data"),
        I18n::t("The component was not fully checked. "
                "LaptopCheck does not declare the device healthy without facts."),
        snapshot);
}

DiagnosticResult GuidedModule::makeResult(HealthStatus status,
                                          const QString &headline,
                                          const QString &summary,
                                          const DiagnosticSnapshot &snapshot) const
{
    DiagnosticResult result;
    result.moduleId = id();
    result.moduleTitle = title();
    result.status = status;
    result.headline = headline;
    result.summary = summary;
    result.details = guide().limitations;
    result.metrics = snapshot.metrics;
    result.userNotes = snapshot.userNotes;
    result.demonstration = isDemonstration();
    result.interactive = hasInteractivePanel();
    result.collectionAttempted = snapshot.automaticAttempted;
    result.collectionSucceeded = snapshot.automaticSucceeded;
    result.checkKind = checkKind();
    result.completedAt = QDateTime::currentDateTime();
    result.analysisMethod = I18n::t("%1 | verdict: %2")
                                .arg(guide().autoCollectHint.isEmpty() ? guide().limitations : guide().autoCollectHint,
                                     headline);
    result.statusReason = I18n::t("%1. %2").arg(headline, summary);
    if (!snapshot.automaticMessage.isEmpty()) {
        result.findings << snapshot.automaticMessage;
    }
    if (!snapshot.manualSummary.trimmed().isEmpty()) {
        result.findings << I18n::t("Manual entry: %1").arg(snapshot.manualSummary.trimmed());
    }
    return result;
}

Metric GuidedModule::metric(const QString &key,
                            const QString &label,
                            const QString &value,
                            const QString &unit,
                            const QString &source,
                            bool available)
{
    Metric item;
    item.key = key;
    item.label = label;
    item.value = value;
    item.unit = unit;
    item.source = source;
    item.available = available;
    return item;
}

Metric GuidedModule::missingMetric(const QString &key, const QString &label, const QString &reason)
{
    return metric(key, label, reason, {}, QStringLiteral("unavailable"), false);
}

std::optional<Metric> GuidedModule::findMetric(const DiagnosticSnapshot &snapshot, const QString &key)
{
    for (const Metric &item : snapshot.metrics) {
        if (item.key == key) {
            return item;
        }
    }
    return std::nullopt;
}

} // namespace lc