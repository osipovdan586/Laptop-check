#include "DiagnosticEngine/DiagnosticSession.h"
#include "i18n/I18n.h"

namespace lc {

DiagnosticSession::DiagnosticSession(QObject *parent)
    : QObject(parent)
    , m_startedAt(QDateTime::currentDateTime())
{
}

void DiagnosticSession::reset()
{
    m_hardware = {};
    m_claimed = {};
    m_comparison = {};
    m_assessment = {};
    m_hasAssessment = false;
    m_results.clear();
    m_notes.clear();
    m_startedAt = QDateTime::currentDateTime();
    emit changed();
}

void DiagnosticSession::setClaimedSpecs(const ClaimedSpecs &specs)
{
    m_claimed = specs;
    emit changed();
}

void DiagnosticSession::setComparison(const ComparisonReport &report)
{
    m_comparison = report;
    emit changed();
}

void DiagnosticSession::setAssessment(const OverallAssessment &assessment)
{
    m_assessment = assessment;
    m_hasAssessment = true;
    emit changed();
}

void DiagnosticSession::setHardware(const HardwareSnapshot &hardware)
{
    m_hardware = hardware;
    emit changed();
}

void DiagnosticSession::storeResult(const DiagnosticResult &result)
{
    m_results.insert(result.moduleId, result);
    emit changed();
}

std::optional<DiagnosticResult> DiagnosticSession::result(const QString &moduleId) const
{
    if (!m_results.contains(moduleId)) {
        return std::nullopt;
    }
    return m_results.value(moduleId);
}

QVector<DiagnosticResult> DiagnosticSession::results() const
{
    return QVector<DiagnosticResult>(m_results.begin(), m_results.end());
}

QStringList DiagnosticSession::userNotes() const
{
    return m_notes;
}

void DiagnosticSession::addUserNote(const QString &note)
{
    const QString trimmed = note.trimmed();
    if (!trimmed.isEmpty()) {
        m_notes << trimmed;
        emit changed();
    }
}

int DiagnosticSession::completedCount() const
{
    return m_results.size();
}

HealthStatus DiagnosticSession::overallTechnicalStatus() const
{
    if (m_results.isEmpty()) {
        return HealthStatus::NotChecked;
    }

    bool anyConfirmedProblem = false;
    bool anyAttention = false;
    bool anyGood = false;
    bool anyChecked = false;

    for (const DiagnosticResult &result : m_results) {
        switch (result.status) {
        case HealthStatus::Problem:
            anyChecked = true;
            if (result.moduleId == QStringLiteral("battery")) {
                anyAttention = true;
            } else if (result.checkKind == CheckKind::Manual && result.manualGrade == ManualGrade::Bad) {
                anyConfirmedProblem = true;
            } else if (result.checkKind != CheckKind::Manual) {
                anyConfirmedProblem = true;
            } else {
                anyAttention = true;
            }
            break;
        case HealthStatus::Attention:
            anyChecked = true;
            anyAttention = true;
            break;
        case HealthStatus::Good:
            anyChecked = true;
            anyGood = true;
            break;
        case HealthStatus::Error:
        case HealthStatus::InsufficientData:
        case HealthStatus::NotChecked:
        case HealthStatus::ManualCheckRequired:
            break;
        }
    }

    if (anyConfirmedProblem) {
        return HealthStatus::Problem;
    }
    if (anyAttention) {
        return HealthStatus::Attention;
    }
    if (anyGood) {
        return HealthStatus::Good;
    }
    if (!anyChecked) {
        return HealthStatus::NotChecked;
    }
    return HealthStatus::InsufficientData;
}

QString DiagnosticSession::overallTechnicalSummary() const
{
    switch (overallTechnicalStatus()) {
    case HealthStatus::Good:
        return I18n::t("Completed checks show no obvious technical problems. This is not a statement about whether the device is new.");
    case HealthStatus::Attention:
        return I18n::t("There are points that require attention before making a purchase.");
    case HealthStatus::Problem:
        return I18n::t("Technical problems or damage have been detected.");
    case HealthStatus::InsufficientData:
        return I18n::t("Some checks did not provide enough data. Missing data alone is not a fault.");
    case HealthStatus::NotChecked:
        return I18n::t("Inspections have not yet been carried out.");
    case HealthStatus::Error:
        return I18n::t("Some of the automatic checks ended with a technical error.");
    case HealthStatus::ManualCheckRequired:
        return I18n::t("Some checks require user involvement.");
    }
    return {};
}

} // namespace lc
