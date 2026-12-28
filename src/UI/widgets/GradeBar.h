#pragma once

#include "core/Types.h"

#include <QWidget>

class QPushButton;

namespace lc {

class GradeBar : public QWidget {
    Q_OBJECT

public:
    explicit GradeBar(QWidget *parent = nullptr);
    void setGrade(ManualGrade grade);
    ManualGrade grade() const { return m_grade; }

signals:
    void gradeChosen(lc::ManualGrade grade);

private:
    void syncButtons();

    ManualGrade m_grade = ManualGrade::NotTested;
    QPushButton *m_good = nullptr;
    QPushButton *m_medium = nullptr;
    QPushButton *m_bad = nullptr;
    QPushButton *m_skip = nullptr;
};

} // namespace lc
