#pragma once

#include "core/Types.h"

#include <QMap>
#include <QObject>

namespace lc {

class DiagnosticSession : public QObject {
    Q_OBJECT

public:
    explicit DiagnosticSession(QObject *parent = nullptr);

    void reset();
    void setHardware(const HardwareSnapshot &hardware);
    HardwareSnapshot hardware() const { return m_hardware; }

    void setClaimedSpecs(const ClaimedSpecs &specs);
    ClaimedSpecs claimedSpecs() const { return m_claimed; }

    void setComparison(const ComparisonReport &report);
    ComparisonReport comparison() const { return m_comparison; }

    void setAssessment(const OverallAssessment &assessment);
    OverallAssessment assessment() const { return m_assessment; }
    bool hasAssessment() const { return m_hasAssessment; }

    void storeResult(const DiagnosticResult &result);
    std::optional<DiagnosticResult> result(const QString &moduleId) const;
    QVector<DiagnosticResult> results() const;
    QStringList userNotes() const;
    void addUserNote(const QString &note);

    int completedCount() const;
    HealthStatus overallTechnicalStatus() const;
    QString overallTechnicalSummary() const;
    QDateTime startedAt() const { return m_startedAt; }

    void setDeviceType(DeviceType type) { m_deviceType = type; }
    DeviceType deviceType() const { return m_deviceType; }

signals:
    void changed();

private:
    HardwareSnapshot m_hardware;
    ClaimedSpecs m_claimed;
    ComparisonReport m_comparison;
    OverallAssessment m_assessment;
    bool m_hasAssessment = false;
    QMap<QString, DiagnosticResult> m_results;
    QStringList m_notes;
    QDateTime m_startedAt;
    DeviceType m_deviceType = DeviceType::Unset;
};

} // namespace lc
