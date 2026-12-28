#include "UI/widgets/StatusBadge.h"

namespace lc {

StatusBadge::StatusBadge(QWidget *parent)
    : QLabel(parent)
{
    setAlignment(Qt::AlignCenter);
    setMinimumHeight(28);
    setStatus(HealthStatus::NotChecked);
}

void StatusBadge::setStatus(HealthStatus status)
{
    QString background = QStringLiteral("#2A3140");
    QString color = QStringLiteral("#D5DDEA");
    switch (status) {
    case HealthStatus::Good:
        background = QStringLiteral("#163528");
        color = QStringLiteral("#5EE0A8");
        break;
    case HealthStatus::Attention:
        background = QStringLiteral("#3A2E14");
        color = QStringLiteral("#F5C15A");
        break;
    case HealthStatus::Problem:
        background = QStringLiteral("#3A1B24");
        color = QStringLiteral("#FF7A90");
        break;
    case HealthStatus::InsufficientData:
        background = QStringLiteral("#1E2A3C");
        color = QStringLiteral("#8CB4FF");
        break;
    case HealthStatus::NotChecked:
        break;
    case HealthStatus::Error:
        background = QStringLiteral("#3A1B24");
        color = QStringLiteral("#FFB4C0");
        break;
    case HealthStatus::ManualCheckRequired:
        background = QStringLiteral("#2A2438");
        color = QStringLiteral("#C9B6FF");
        break;
    }

    setText(healthStatusLabel(status));
    setStyleSheet(QStringLiteral(
                      "QLabel { background:%1; color:%2; border-radius:10px; padding:4px 10px; font-weight:650; }")
                      .arg(background, color));
}

} // namespace lc
