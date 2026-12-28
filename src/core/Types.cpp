#include "core/Types.h"

#include "i18n/I18n.h"

#include <QJsonObject>

namespace lc {

bool ClaimedSpecs::isEmpty() const
{
    return manufacturer.trimmed().isEmpty()
        && model.trimmed().isEmpty()
        && cpu.trimmed().isEmpty()
        && gpu.trimmed().isEmpty()
        && ram.trimmed().isEmpty()
        && ramType.trimmed().isEmpty()
        && storage.trimmed().isEmpty()
        && displayResolution.trimmed().isEmpty()
        && refreshRate.trimmed().isEmpty()
        && batteryCapacity.trimmed().isEmpty()
        && os.trimmed().isEmpty();
}

QString healthStatusLabel(HealthStatus status)
{
    switch (status) {
    case HealthStatus::Good:
        return I18n::t("Good condition");
    case HealthStatus::Attention:
        return I18n::t("Needs attention");
    case HealthStatus::Problem:
        return I18n::t("Problem found");
    case HealthStatus::InsufficientData:
        return I18n::t("Insufficient data");
    case HealthStatus::NotChecked:
        return I18n::t("Not checked");
    case HealthStatus::Error:
        return I18n::t("Check error");
    case HealthStatus::ManualCheckRequired:
        return I18n::t("Manual check required");
    }
    return I18n::t("Insufficient data");
}

QString healthStatusHint(HealthStatus status)
{
    switch (status) {
    case HealthStatus::Good:
        return I18n::t("No obvious issues in the collected data. This is not a guarantee of hidden defects.");
    case HealthStatus::Attention:
        return I18n::t("Signs of wear or deviation. Worth clarifying before you buy.");
    case HealthStatus::Problem:
        return I18n::t("Clear faults or serious deviations were found.");
    case HealthStatus::InsufficientData:
        return I18n::t("Not enough data for a reliable rating on this item. This is not a confirmed fault.");
    case HealthStatus::NotChecked:
        return I18n::t("This check was not run. That is not a fault and does not lower the overall score as a defect.");
    case HealthStatus::Error:
        return I18n::t("Data could not be collected due to a technical error. This is not a verdict on the component.");
    case HealthStatus::ManualCheckRequired:
        return I18n::t("The component was only detected automatically. User verification is needed.");
    }
    return {};
}

QString batteryHealthCode(HealthStatus status)
{
    switch (status) {
    case HealthStatus::Good:
        return QStringLiteral("GOOD");
    case HealthStatus::Attention:
        return QStringLiteral("WARNING");
    case HealthStatus::Problem:
        return QStringLiteral("BAD");
    case HealthStatus::InsufficientData:
        return QStringLiteral("INSUFFICIENT_DATA");
    case HealthStatus::NotChecked:
        return QStringLiteral("INSUFFICIENT_DATA");
    case HealthStatus::Error:
        return QStringLiteral("INSUFFICIENT_DATA");
    case HealthStatus::ManualCheckRequired:
        return QStringLiteral("INSUFFICIENT_DATA");
    }
    return QStringLiteral("INSUFFICIENT_DATA");
}

QString chargeLimitTrustLabel(ChargeLimitTrust trust)
{
    switch (trust) {
    case ChargeLimitTrust::UserReported:
        return QStringLiteral("USER_REPORTED");
    case ChargeLimitTrust::Detected:
        return QStringLiteral("DETECTED");
    case ChargeLimitTrust::Unknown:
        return QStringLiteral("UNKNOWN");
    }
    return QStringLiteral("UNKNOWN");
}

QString checkKindLabel(CheckKind kind)
{
    switch (kind) {
    case CheckKind::Automatic:
        return QStringLiteral("AUTOMATIC");
    case CheckKind::Manual:
        return QStringLiteral("MANUAL");
    }
    return QStringLiteral("AUTOMATIC");
}

QString manualGradeLabel(ManualGrade grade)
{
    switch (grade) {
    case ManualGrade::Good:
        return QStringLiteral("GOOD");
    case ManualGrade::Medium:
        return QStringLiteral("MEDIUM");
    case ManualGrade::Bad:
        return QStringLiteral("BAD");
    case ManualGrade::NotTested:
        return QStringLiteral("NOT TESTED");
    }
    return QStringLiteral("NOT TESTED");
}

HealthStatus healthStatusFromManualGrade(ManualGrade grade)
{
    switch (grade) {
    case ManualGrade::Good:
        return HealthStatus::Good;
    case ManualGrade::Medium:
        return HealthStatus::Attention;
    case ManualGrade::Bad:
        return HealthStatus::Problem;
    case ManualGrade::NotTested:
        return HealthStatus::NotChecked;
    }
    return HealthStatus::NotChecked;
}

ManualGrade manualGradeFromHealthStatus(HealthStatus status)
{
    switch (status) {
    case HealthStatus::Good:
        return ManualGrade::Good;
    case HealthStatus::Attention:
        return ManualGrade::Medium;
    case HealthStatus::Problem:
        return ManualGrade::Bad;
    default:
        return ManualGrade::NotTested;
    }
}

QString overallVerdictLabel(OverallVerdict verdict)
{
    switch (verdict) {
    case OverallVerdict::Good:
        return I18n::t("Good");
    case OverallVerdict::Medium:
        return I18n::t("Medium");
    case OverallVerdict::Bad:
        return I18n::t("Bad");
    }
    return I18n::t("Medium");
}

QString overallVerdictHint(OverallVerdict verdict)
{
    switch (verdict) {
    case OverallVerdict::Good:
        return I18n::t("No serious faults in the data that was checked. Untested items and missing optional sensors are not treated as faults.");
    case OverallVerdict::Medium:
        return I18n::t("Confirmed notes or wear worth considering before purchase. This is not the same as a critical fault.");
    case OverallVerdict::Bad:
        return I18n::t("Confirmed serious faults were found. Minor notes and missing data alone do not land here.");
    }
    return {};
}

QString scoreEvidenceLabel(ScoreEvidence evidence)
{
    switch (evidence) {
    case ScoreEvidence::Confirmed:
        return I18n::t("confirmed");
    case ScoreEvidence::Suspected:
        return I18n::t("suspected");
    case ScoreEvidence::NotAFault:
        return I18n::t("not a fault");
    }
    return I18n::t("not a fault");
}

QString comparisonOutcomeLabel(ComparisonOutcome outcome)
{
    switch (outcome) {
    case ComparisonOutcome::Match:
        return I18n::t("Match");
    case ComparisonOutcome::Mismatch:
        return I18n::t("Mismatch");
    case ComparisonOutcome::Skipped:
        return I18n::t("Not specified");
    case ComparisonOutcome::CouldNotVerify:
        return I18n::t("Could not verify");
    }
    return {};
}

QString issueSeverityLabel(IssueSeverity severity)
{
    switch (severity) {
    case IssueSeverity::Info:
        return I18n::t("Info");
    case IssueSeverity::Warning:
        return I18n::t("Warning");
    case IssueSeverity::Critical:
        return I18n::t("Critical");
    }
    return {};
}

QJsonObject claimedSpecsToJson(const ClaimedSpecs &specs)
{
    QJsonObject object;
    object.insert(QStringLiteral("manufacturer"), specs.manufacturer);
    object.insert(QStringLiteral("model"), specs.model);
    object.insert(QStringLiteral("cpu"), specs.cpu);
    object.insert(QStringLiteral("gpu"), specs.gpu);
    object.insert(QStringLiteral("ram"), specs.ram);
    object.insert(QStringLiteral("ramType"), specs.ramType);
    object.insert(QStringLiteral("storage"), specs.storage);
    object.insert(QStringLiteral("displayResolution"), specs.displayResolution);
    object.insert(QStringLiteral("refreshRate"), specs.refreshRate);
    object.insert(QStringLiteral("batteryCapacity"), specs.batteryCapacity);
    object.insert(QStringLiteral("os"), specs.os);
    return object;
}

ClaimedSpecs claimedSpecsFromJson(const QJsonObject &object)
{
    ClaimedSpecs specs;
    specs.manufacturer = object.value(QStringLiteral("manufacturer")).toString();
    specs.model = object.value(QStringLiteral("model")).toString();
    specs.cpu = object.value(QStringLiteral("cpu")).toString();
    specs.gpu = object.value(QStringLiteral("gpu")).toString();
    specs.ram = object.value(QStringLiteral("ram")).toString();
    specs.ramType = object.value(QStringLiteral("ramType")).toString();
    specs.storage = object.value(QStringLiteral("storage")).toString();
    specs.displayResolution = object.value(QStringLiteral("displayResolution")).toString();
    specs.refreshRate = object.value(QStringLiteral("refreshRate")).toString();
    specs.batteryCapacity = object.value(QStringLiteral("batteryCapacity")).toString();
    specs.os = object.value(QStringLiteral("os")).toString();
    return specs;
}

QString collectionModeLabel(CollectionMode mode)
{
    switch (mode) {
    case CollectionMode::Automatic:
        return I18n::t("Automatic");
    case CollectionMode::Manual:
        return I18n::t("Manual");
    case CollectionMode::Mixed:
        return I18n::t("Automatic and manual");
    case CollectionMode::Interactive:
        return I18n::t("Interactive check");
    }
    return {};
}

QString formatBytes(quint64 bytes)
{
    const double kb = 1024.0;
    if (bytes < 1024) {
        return I18n::t("%1 B", QString::number(bytes));
    }
    const double valueKb = static_cast<double>(bytes) / kb;
    if (valueKb < 1024.0) {
        return I18n::t("%1 KB", QString::number(valueKb, 'f', 1));
    }
    const double valueMb = valueKb / kb;
    if (valueMb < 1024.0) {
        return I18n::t("%1 MB", QString::number(valueMb, 'f', 1));
    }
    const double valueGb = valueMb / kb;
    if (valueGb < 1024.0) {
        return I18n::t("%1 GB", QString::number(valueGb, 'f', 1));
    }
    return I18n::t("%1 TB", QString::number(valueGb / kb, 'f', 2));
}

QString deviceTypeLabel(DeviceType type)
{
    switch (type) {
    case DeviceType::Laptop:
        return I18n::t("Laptop");
    case DeviceType::Desktop:
        return I18n::t("Desktop PC");
    case DeviceType::Unset:
        break;
    }
    return I18n::t("Not selected");
}

QString deviceTypeCode(DeviceType type)
{
    switch (type) {
    case DeviceType::Laptop:
        return QStringLiteral("laptop");
    case DeviceType::Desktop:
        return QStringLiteral("desktop");
    case DeviceType::Unset:
        break;
    }
    return {};
}

DeviceType deviceTypeFromCode(const QString &code)
{
    const QString normalized = code.trimmed().toLower();
    if (normalized == QLatin1String("laptop")) {
        return DeviceType::Laptop;
    }
    if (normalized == QLatin1String("desktop")) {
        return DeviceType::Desktop;
    }
    return DeviceType::Unset;
}

QString wizardStepTitle(WizardStep step)
{
    switch (step) {
    case WizardStep::What:
        return I18n::t("What are we checking?");
    case WizardStep::How:
        return I18n::t("What do you need to do?");
    case WizardStep::Criteria:
        return I18n::t("What counts as a good result?");
    case WizardStep::Collect:
        return I18n::t("Collecting results");
    case WizardStep::Analyze:
        return I18n::t("Analysis");
    case WizardStep::Continue:
        return I18n::t("Continue");
    case WizardStep::Count:
        break;
    }
    return {};
}

} // namespace lc