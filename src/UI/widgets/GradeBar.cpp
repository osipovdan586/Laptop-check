#include "UI/widgets/GradeBar.h"

#include "i18n/I18n.h"

#include <QGridLayout>
#include <QPushButton>

namespace lc {

GradeBar::GradeBar(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto make = [](const QString &text, const QString &objectName) {
        auto *button = new QPushButton(text);
        button->setObjectName(objectName);
        button->setCheckable(true);
        button->setMinimumHeight(58);
        button->setCursor(Qt::PointingHandCursor);
        return button;
    };

    m_good = make(I18n::t("GOOD\nall normal"), QStringLiteral("GradeGood"));
    m_medium = make(I18n::t("MEDIUM\nminor issues"), QStringLiteral("GradeMedium"));
    m_bad = make(I18n::t("BAD\ndefect found"), QStringLiteral("GradeBad"));
    m_skip = make(I18n::t("NOT TESTED\nskip"), QStringLiteral("GradeSkip"));

    layout->addWidget(m_good, 0, 0);
    layout->addWidget(m_medium, 0, 1);
    layout->addWidget(m_bad, 1, 0);
    layout->addWidget(m_skip, 1, 1);

    connect(m_good, &QPushButton::clicked, this, [this]() { emit gradeChosen(ManualGrade::Good); });
    connect(m_medium, &QPushButton::clicked, this, [this]() { emit gradeChosen(ManualGrade::Medium); });
    connect(m_bad, &QPushButton::clicked, this, [this]() { emit gradeChosen(ManualGrade::Bad); });
    connect(m_skip, &QPushButton::clicked, this, [this]() { emit gradeChosen(ManualGrade::NotTested); });
}

void GradeBar::setGrade(ManualGrade grade)
{
    m_grade = grade;
    syncButtons();
}

void GradeBar::syncButtons()
{
    m_good->setChecked(m_grade == ManualGrade::Good);
    m_medium->setChecked(m_grade == ManualGrade::Medium);
    m_bad->setChecked(m_grade == ManualGrade::Bad);
    m_skip->setChecked(m_grade == ManualGrade::NotTested);
}

} // namespace lc