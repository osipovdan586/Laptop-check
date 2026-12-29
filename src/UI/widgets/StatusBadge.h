#pragma once

#include "core/Types.h"

#include <QLabel>

namespace lc {

class StatusBadge : public QLabel {
    Q_OBJECT

public:
    explicit StatusBadge(QWidget *parent = nullptr);
    void setStatus(HealthStatus status);
    void setManualGrade(ManualGrade grade);
    void setUnchecked();
    void setOkText(const QString &text);
};

} // namespace lc
