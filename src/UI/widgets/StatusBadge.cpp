#include "UI/widgets/StatusBadge.h"

#include "i18n/I18n.h"

namespace lc {
namespace {

void applyBadgeStyle(QLabel *label, const QString &text, const QString &background, const QString &color)
{
    label->setText(text);
    label->setStyleSheet(QStringLiteral(
                             "QLabel { background:%1; color:%2; border-radius:6px; padding:3px 8px; "
                             "font-weight:700; font-size:11px; letter-spacing:0.4px; }")
                             .arg(background, color));
}

} // namespace

StatusBadge::StatusBadge(QWidget *parent)
    : QLabel(parent)
{
    setAlignment(Qt::AlignCenter);
    setUnchecked();
}

void StatusBadge::setUnchecked()
{
    applyBadgeStyle(this,
                    I18n::t("Not checked"),
                    QStringLiteral("transparent"),
                    QStringLiteral("#6B7280"));
}

void StatusBadge::setOkText(const QString &text)
{
    applyBadgeStyle(this,
                    text,
                    QStringLiteral("rgba(16, 185, 129, 0.16)"),
                    QStringLiteral("#34D399"));
}

void StatusBadge::setManualGrade(ManualGrade grade)
{
    switch (grade) {
    case ManualGrade::Good:
        applyBadgeStyle(this, QStringLiteral("GOOD"),
                        QStringLiteral("rgba(16, 185, 129, 0.16)"), QStringLiteral("#10B981"));
        break;
    case ManualGrade::Medium:
        applyBadgeStyle(this, QStringLiteral("MEDIUM"),
                        QStringLiteral("rgba(245, 158, 11, 0.16)"), QStringLiteral("#F59E0B"));
        break;
    case ManualGrade::Bad:
        applyBadgeStyle(this, QStringLiteral("BAD"),
                        QStringLiteral("rgba(239, 68, 68, 0.16)"), QStringLiteral("#EF4444"));
        break;
    case ManualGrade::NotTested:
        setUnchecked();
        break;
    }
}

void StatusBadge::setStatus(HealthStatus status)
{
    switch (status) {
    case HealthStatus::Good:
        setManualGrade(ManualGrade::Good);
        return;
    case HealthStatus::Attention:
        setManualGrade(ManualGrade::Medium);
        return;
    case HealthStatus::Problem:
    case HealthStatus::Error:
        setManualGrade(ManualGrade::Bad);
        return;
    case HealthStatus::NotChecked:
        setUnchecked();
        return;
    case HealthStatus::InsufficientData:
        applyBadgeStyle(this,
                        healthStatusLabel(status),
                        QStringLiteral("rgba(59, 130, 246, 0.14)"),
                        QStringLiteral("#60A5FA"));
        return;
    case HealthStatus::ManualCheckRequired:
        applyBadgeStyle(this,
                        healthStatusLabel(status),
                        QStringLiteral("rgba(167, 139, 250, 0.16)"),
                        QStringLiteral("#C4B5FD"));
        return;
    }
}

} // namespace lc
