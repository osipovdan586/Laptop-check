#include "UI/pages/HomePage.h"

#include "UI/Theme.h"
#include "UI/UiIcons.h"
#include "UI/widgets/StatusBadge.h"
#include "UI/widgets/UiCard.h"
#include "i18n/I18n.h"

#include <QDate>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace lc {
namespace {

QWidget *featureColumn(const QString &iconName, const QString &title, const QString &body)
{
    auto *column = new QWidget;
    auto *layout = new QHBoxLayout(column);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(12);
    auto *icon = new QLabel;
    icon->setPixmap(UiIcons::pixmap(iconName, QColor(QStringLiteral("#3B82F6")), 18));
    icon->setFixedSize(22, 22);
    auto *text = new QVBoxLayout;
    text->setContentsMargins(0, 0, 0, 0);
    text->setSpacing(4);
    auto *heading = new QLabel(title);
    heading->setStyleSheet(QStringLiteral("font-weight:650;"));
    auto *copy = new QLabel(body);
    copy->setObjectName(QStringLiteral("Muted"));
    copy->setWordWrap(true);
    text->addWidget(heading);
    text->addWidget(copy);
    layout->addWidget(icon, 0, Qt::AlignTop);
    layout->addLayout(text, 1);
    return column;
}

QFrame *vLine()
{
    auto *line = new QFrame;
    line->setObjectName(QStringLiteral("VLine"));
    line->setFrameShape(QFrame::NoFrame);
    line->setFixedWidth(1);
    return line;
}

QWidget *stepRow(int number, const QString &title, const QString &body)
{
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto *index = new QLabel(QString::number(number));
    index->setFixedSize(26, 26);
    index->setAlignment(Qt::AlignCenter);
    index->setStyleSheet(QStringLiteral(
        "background:#0D1118; border:1px solid rgba(255,255,255,0.08); border-radius:8px; "
        "font-weight:700; color:#9CA3AF;"));
    Theme::applyTabularNums(index);
    auto *text = new QVBoxLayout;
    text->setContentsMargins(0, 0, 0, 0);
    text->setSpacing(2);
    auto *heading = new QLabel(title);
    heading->setStyleSheet(QStringLiteral("font-weight:650;"));
    auto *copy = new QLabel(body);
    copy->setObjectName(QStringLiteral("Dim"));
    copy->setWordWrap(true);
    text->addWidget(heading);
    text->addWidget(copy);
    layout->addWidget(index, 0, Qt::AlignTop);
    layout->addLayout(text, 1);
    return row;
}

QWidget *autoChip(const QString &iconName, const QString &label)
{
    auto *chip = new QFrame;
    chip->setObjectName(QStringLiteral("SoftChip"));
    auto *layout = new QHBoxLayout(chip);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);
    auto *icon = new QLabel;
    icon->setPixmap(UiIcons::pixmap(iconName, QColor(QStringLiteral("#3B82F6")), 16));
    auto *text = new QLabel(label);
    text->setStyleSheet(QStringLiteral("font-weight:600;"));
    layout->addWidget(icon);
    layout->addWidget(text, 1);
    return chip;
}

ManualGrade combinedGrade(const DiagnosticSession &session, const QStringList &ids)
{
    ManualGrade worst = ManualGrade::NotTested;
    auto rank = [](ManualGrade grade) {
        switch (grade) {
        case ManualGrade::Bad:
            return 3;
        case ManualGrade::Medium:
            return 2;
        case ManualGrade::Good:
            return 1;
        case ManualGrade::NotTested:
            return 0;
        }
        return 0;
    };
    for (const QString &id : ids) {
        const auto result = session.result(id);
        const ManualGrade grade = result ? result->manualGrade : ManualGrade::NotTested;
        if (rank(grade) > rank(worst)) {
            worst = grade;
        }
    }
    return worst;
}

} // namespace

HomePage::HomePage(DiagnosticEngine *engine, TestHistory *history, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
    , m_history(history)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(18);

    m_warning = new QLabel;
    m_warning->setObjectName(QStringLiteral("ProfileWarning"));
    m_warning->setWordWrap(true);
    m_warning->setVisible(false);

    auto *eyebrow = new QLabel(I18n::t("AUTOMATIC DIAGNOSTICS · COMPONENT TIER LIST"));
    eyebrow->setObjectName(QStringLiteral("Eyebrow"));
    eyebrow->setWordWrap(true);

    auto *heroRow = new QHBoxLayout;
    heroRow->setSpacing(12);
    m_title = new QLabel(I18n::t("Check your laptop before you buy"));
    m_title->setObjectName(QStringLiteral("HeroTitle"));
    m_title->setWordWrap(true);
    m_title->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_lastScan = new QLabel;
    m_lastScan->setObjectName(QStringLiteral("Pill"));
    Theme::applyTabularNums(m_lastScan);
    auto *start = new QPushButton(I18n::t("Start check"));
    start->setObjectName(QStringLiteral("Primary"));
    start->setIcon(UiIcons::icon(QStringLiteral("play"), QColor(Qt::white), 14));
    start->setCursor(Qt::PointingHandCursor);
    start->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    heroRow->addWidget(m_title, 1);
    heroRow->addWidget(m_lastScan, 0, Qt::AlignTop);
    heroRow->addWidget(start, 0, Qt::AlignTop);

    m_subtitle = new QLabel(I18n::t(
        "LaptopCheck reads what Windows can report, then guides you through the screen, keyboard, "
        "audio, camera, ports and chassis. You grade each one GOOD, MEDIUM or BAD."));
    m_subtitle->setObjectName(QStringLiteral("HeroSubtitle"));
    m_subtitle->setWordWrap(true);
    m_subtitle->setMaximumWidth(720);

    auto *features = new QFrame;
    features->setObjectName(QStringLiteral("Card"));
    auto *featureRow = new QHBoxLayout(features);
    featureRow->setContentsMargins(4, 2, 4, 2);
    featureRow->setSpacing(0);
    featureRow->addWidget(featureColumn(QStringLiteral("checks"),
                                        I18n::t("Clear steps"),
                                        I18n::t("Each check explains what to do and what a normal result looks like.")),
                          1);
    featureRow->addWidget(vLine());
    featureRow->addWidget(featureColumn(QStringLiteral("shield"),
                                        I18n::t("Honest data"),
                                        I18n::t("No invented temperatures. Nothing is marked healthy without a check.")),
                          1);
    featureRow->addWidget(vLine());
    featureRow->addWidget(featureColumn(QStringLiteral("file"),
                                        I18n::t("PDF report"),
                                        I18n::t("Save results, notes and recommendations as a PDF when you finish.")),
                          1);

    auto *bottom = new QHBoxLayout;
    bottom->setSpacing(16);

    auto *tierCard = new UiCard;
    auto *legend = new QWidget;
    auto *legendRow = new QHBoxLayout(legend);
    legendRow->setContentsMargins(0, 0, 0, 0);
    legendRow->setSpacing(6);
    auto addLegend = [&](ManualGrade grade) {
        auto *badge = new StatusBadge;
        badge->setManualGrade(grade);
        legendRow->addWidget(badge);
    };
    addLegend(ManualGrade::Good);
    addLegend(ManualGrade::Medium);
    addLegend(ManualGrade::Bad);
    tierCard->setHeader(I18n::t("Component tier list"),
                        I18n::t("Graded by you during the check"),
                        legend);

    const struct {
        QString icon;
        const char *title;
        const char *hint;
        QStringList ids;
    } rows[] = {
        {QStringLiteral("screen"), QT_TR_NOOP("Screen"), QT_TR_NOOP("Dead pixels, backlight bleed"), {QStringLiteral("display")}},
        {QStringLiteral("keyboard"), QT_TR_NOOP("Keyboard"), QT_TR_NOOP("Every key, plus FN layer"), {QStringLiteral("keyboard")}},
        {QStringLiteral("audio"), QT_TR_NOOP("Audio"), QT_TR_NOOP("Speakers & mic"), {QStringLiteral("speakers"), QStringLiteral("microphone")}},
        {QStringLiteral("camera"), QT_TR_NOOP("Camera"), QT_TR_NOOP("Focus & noise"), {QStringLiteral("camera")}},
        {QStringLiteral("ports"), QT_TR_NOOP("Ports"), QT_TR_NOOP("USB, HDMI, charging"), {QStringLiteral("ports")}},
        {QStringLiteral("chassis"), QT_TR_NOOP("Chassis"), QT_TR_NOOP("Hinges, screws, screen fit"), {QStringLiteral("chassis")}},
    };

    for (const auto &row : rows) {
        auto *line = new QFrame;
        line->setObjectName(QStringLiteral("TierRow"));
        auto *lineLayout = new QHBoxLayout(line);
        lineLayout->setContentsMargins(0, 8, 0, 8);
        lineLayout->setSpacing(12);
        auto *iconWrap = new QFrame;
        iconWrap->setObjectName(QStringLiteral("Inner"));
        iconWrap->setFixedSize(36, 36);
        auto *iconLayout = new QHBoxLayout(iconWrap);
        iconLayout->setContentsMargins(0, 0, 0, 0);
        auto *icon = new QLabel;
        icon->setAlignment(Qt::AlignCenter);
        icon->setPixmap(UiIcons::pixmap(row.icon, QColor(QStringLiteral("#9CA3AF")), 16));
        iconLayout->addWidget(icon);
        auto *text = new QVBoxLayout;
        text->setContentsMargins(0, 0, 0, 0);
        text->setSpacing(1);
        auto *name = new QLabel(I18n::t(row.title));
        name->setStyleSheet(QStringLiteral("font-weight:650;"));
        auto *hint = new QLabel(I18n::t(row.hint));
        hint->setObjectName(QStringLiteral("Dim"));
        hint->setStyleSheet(QStringLiteral("font-size:12px; color:#6B7280;"));
        text->addWidget(name);
        text->addWidget(hint);
        auto *badge = new StatusBadge;
        lineLayout->addWidget(iconWrap);
        lineLayout->addLayout(text, 1);
        lineLayout->addWidget(badge, 0, Qt::AlignVCenter);
        tierCard->body()->addWidget(line);
        m_tierBadges.append(badge);
        badge->setProperty("moduleIds", row.ids);
        if (&row != &rows[5]) {
            auto *rule = new QFrame;
            rule->setObjectName(QStringLiteral("VLine"));
            rule->setFixedHeight(1);
            rule->setFrameShape(QFrame::NoFrame);
            tierCard->body()->addWidget(rule);
        }
    }

    auto *tierFooter = new QHBoxLayout;
    m_gradedCount = new QLabel;
    m_gradedCount->setObjectName(QStringLiteral("Dim"));
    auto *openComponents = new QPushButton(I18n::t("Open components →"));
    openComponents->setObjectName(QStringLiteral("Link"));
    openComponents->setCursor(Qt::PointingHandCursor);
    tierFooter->addWidget(m_gradedCount, 1);
    tierFooter->addWidget(openComponents, 0, Qt::AlignRight);
    tierCard->body()->addLayout(tierFooter);

    auto *rightCol = new QVBoxLayout;
    rightCol->setSpacing(16);

    auto *howCard = new UiCard;
    howCard->setHeader(I18n::t("How a check runs"), I18n::t("About 10 minutes"));
    howCard->body()->addWidget(stepRow(1, I18n::t("Read system data"),
                                       I18n::t("Model, RAM, CPU, battery from Windows")));
    howCard->body()->addWidget(stepRow(2, I18n::t("Manual tests"),
                                       I18n::t("Screen, keyboard, audio, camera, ports, chassis")));
    howCard->body()->addWidget(stepRow(3, I18n::t("Grade & export"),
                                       I18n::t("GOOD / MEDIUM / BAD and PDF report")));

    auto *autoCard = new UiCard;
    autoCard->setHeader(I18n::t("Read automatically"), I18n::t("Only what Windows reports"));
    auto *chips = new QGridLayout;
    chips->setContentsMargins(0, 0, 0, 0);
    chips->setHorizontalSpacing(8);
    chips->setVerticalSpacing(8);
    chips->addWidget(autoChip(QStringLiteral("cpu"), I18n::t("Processor")), 0, 0);
    chips->addWidget(autoChip(QStringLiteral("memory"), I18n::t("Memory")), 0, 1);
    chips->addWidget(autoChip(QStringLiteral("storage"), I18n::t("Storage")), 1, 0);
    chips->addWidget(autoChip(QStringLiteral("battery"), I18n::t("Battery")), 1, 1);
    chips->setColumnStretch(0, 1);
    chips->setColumnStretch(1, 1);
    autoCard->body()->addLayout(chips);

    rightCol->addWidget(howCard);
    rightCol->addWidget(autoCard);
    rightCol->addStretch();

    bottom->addWidget(tierCard, 65);
    bottom->addLayout(rightCol, 35);

    layout->addWidget(m_warning);
    layout->addWidget(eyebrow);
    layout->addLayout(heroRow);
    layout->addWidget(m_subtitle);
    layout->addWidget(features);
    layout->addLayout(bottom, 1);

    scroll->setWidget(page);
    root->addWidget(scroll);

    connect(start, &QPushButton::clicked, this, &HomePage::startCheckRequested);
    connect(openComponents, &QPushButton::clicked, this, &HomePage::componentsRequested);
    connect(m_history, &TestHistory::changed, this, &HomePage::refresh);
    refresh();
}

void HomePage::setDeviceType(DeviceType type)
{
    if (type == DeviceType::Desktop) {
        m_title->setText(I18n::t("Check this desktop PC before you buy"));
        m_subtitle->setText(I18n::t(
            "The app first collects available Windows data. Then you inspect the monitors, keyboard, "
            "audio, ports and case and grade them GOOD, MEDIUM or BAD."));
    } else {
        m_title->setText(I18n::t("Check your laptop before you buy"));
        m_subtitle->setText(I18n::t(
            "LaptopCheck reads what Windows can report, then guides you through the screen, keyboard, "
            "audio, camera, ports and chassis. You grade each one GOOD, MEDIUM or BAD."));
    }
}

void HomePage::setProfileWarning(const QString &text)
{
    m_warning->setText(text);
    m_warning->setVisible(!text.trimmed().isEmpty());
}

void HomePage::refresh()
{
    if (m_history != nullptr && !m_history->entries().isEmpty()) {
        const QDateTime when = m_history->entries().first().timestamp.toLocalTime();
        const QString time = when.toString(QStringLiteral("HH:mm"));
        if (when.date() == QDate::currentDate()) {
            m_lastScan->setText(I18n::t("Last scan · Today %1", time));
        } else {
            m_lastScan->setText(I18n::t("Last scan · %1",
                                        when.toString(QStringLiteral("d MMM HH:mm"))));
        }
        m_lastScan->setVisible(true);
    } else {
        m_lastScan->setVisible(false);
    }

    int graded = 0;
    for (StatusBadge *badge : m_tierBadges) {
        const QStringList ids = badge->property("moduleIds").toStringList();
        const ManualGrade grade = combinedGrade(m_engine->session(), ids);
        badge->setManualGrade(grade);
        if (grade != ManualGrade::NotTested) {
            ++graded;
        }
    }
    if (graded == 0) {
        m_gradedCount->setText(I18n::t("0 of 6 graded — start a check to fill the tier list"));
    } else {
        m_gradedCount->setText(I18n::t("%1 of 6 graded").arg(graded));
    }
}

} // namespace lc
