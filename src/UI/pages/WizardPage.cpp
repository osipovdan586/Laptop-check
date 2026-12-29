#include "UI/pages/WizardPage.h"

#include "UI/widgets/DisplayTestWindow.h"
#include "UI/widgets/KeyboardWidget.h"
#include "UI/widgets/StatusBadge.h"
#include "UI/widgets/TouchpadPad.h"
#include "i18n/I18n.h"

#include <algorithm>
#include <QApplication>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace lc {
namespace {

QLabel *wrapped(const QString &text, const QString &objectName = {})
{
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    if (!objectName.isEmpty()) {
        label->setObjectName(objectName);
    }
    return label;
}

QString localizedWizardStepTitle(WizardStep step)
{
    switch (step) {
    case WizardStep::What:
        return I18n::t("What are we checking?");
    case WizardStep::How:
        return I18n::t("What to do");
    case WizardStep::Criteria:
        return I18n::t("What is a good result?");
    case WizardStep::Collect:
        return I18n::t("Getting the result");
    case WizardStep::Analyze:
        return I18n::t("Analysis");
    case WizardStep::Continue:
        return I18n::t("Continue");
    case WizardStep::Count:
        break;
    }
    return {};
}

QString yesNo(bool value)
{
    return value ? I18n::t("Yes") : I18n::t("No");
}

QString portStateNotChecked()
{
    return I18n::t("Not checked");
}

QString portStateOk()
{
    return I18n::t("OK");
}

QString portStateIssue()
{
    return I18n::t("Issue");
}

QString cyclePortState(const QString &current)
{
    if (current == portStateOk()) {
        return portStateIssue();
    }
    if (current == portStateIssue()) {
        return portStateNotChecked();
    }
    return portStateOk();
}

} // namespace

WizardPage::WizardPage(DiagnosticEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(14);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("Back to sections"));
    m_title = new QLabel;
    m_title->setObjectName(QStringLiteral("PageTitle"));
    m_statusBadge = new StatusBadge;
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(m_title, 1);
    header->addWidget(m_statusBadge);

    m_stepLabel = wrapped({}, QStringLiteral("Muted"));
    m_demoBanner = wrapped({}, QStringLiteral("DemoBanner"));
    m_demoBanner->setVisible(false);

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *container = new QWidget;
    auto *containerLayout = new QVBoxLayout(container);
    m_body = wrapped({});
    m_dynamicLayout = new QVBoxLayout;
    m_dynamicLayout->setSpacing(10);
    m_notes = new QPlainTextEdit;
    m_notes->setPlaceholderText(I18n::t("Notes for this check"));
    m_notes->setFixedHeight(90);
    containerLayout->addWidget(m_body);
    containerLayout->addLayout(m_dynamicLayout);
    containerLayout->addWidget(m_notes);
    containerLayout->addStretch();
    scroll->setWidget(container);

    auto *footer = new QHBoxLayout;
    m_backStep = new QPushButton(I18n::t("Back"));
    m_nextStep = new QPushButton(I18n::t("Next"));
    m_nextStep->setObjectName(QStringLiteral("Primary"));
    footer->addWidget(m_backStep);
    footer->addStretch();
    footer->addWidget(m_nextStep);

    root->addLayout(header);
    root->addWidget(m_stepLabel);
    root->addWidget(m_demoBanner);
    root->addWidget(scroll, 1);
    root->addLayout(footer);

    connect(back, &QPushButton::clicked, this, &WizardPage::backToSectionsRequested);
    connect(m_backStep, &QPushButton::clicked, this, [this]() {
        if (m_step == WizardStep::What) {
            emit backToSectionsRequested();
            return;
        }
        goToStep(static_cast<WizardStep>(static_cast<int>(m_step) - 1));
    });
    connect(m_nextStep, &QPushButton::clicked, this, [this]() {
        if (m_step == WizardStep::Collect) {
            fillInteractiveMetrics();
            m_snapshot.userNotes = m_notes->toPlainText();
            analyzeNow();
        }
        if (m_step == WizardStep::Continue) {
            return;
        }
        goToStep(static_cast<WizardStep>(static_cast<int>(m_step) + 1));
    });
}

void WizardPage::startModule(const QString &moduleId)
{
    m_moduleId = moduleId;
    m_snapshot = {};
    m_result = {};
    m_notes->clear();
    m_keyboard = nullptr;
    m_touchpad = nullptr;
    m_portButtons.clear();
    goToStep(WizardStep::What);
}

void WizardPage::goToStep(WizardStep step)
{
    m_step = step;
    rebuildStep();
}

void WizardPage::collectAutomatic()
{
    const QString notes = m_notes->toPlainText();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    m_snapshot = m_engine->collect(m_moduleId);
    QApplication::restoreOverrideCursor();
    m_snapshot.userNotes = notes;
    rebuildStep();
}

void WizardPage::fillInteractiveMetrics()
{
    IDiagnosticModule *module = m_engine->registry().find(m_moduleId);
    if (module == nullptr) {
        return;
    }

    if (m_keyboard != nullptr) {
        auto setMetric = [&](const QString &key, const QString &label, const QString &value,
                             const QString &unit = {}, const QString &source = QStringLiteral("interactive")) {
            for (Metric &item : m_snapshot.metrics) {
                if (item.key == key) {
                    item.value = value;
                    item.available = true;
                    item.source = source;
                    return;
                }
            }
            Metric item;
            item.key = key;
            item.label = label;
            item.value = value;
            item.unit = unit;
            item.source = source;
            item.available = true;
            m_snapshot.metrics << item;
        };
        setMetric(QStringLiteral("layout"), I18n::t("Keyboard layout"), m_keyboard->layoutSummary());
        setMetric(QStringLiteral("progress"), I18n::t("Layout coverage"),
                  QString::number(m_keyboard->progressPercent()), QStringLiteral("%"));
        setMetric(QStringLiteral("required"), I18n::t("Required keys tested"),
                  QStringLiteral("%1/%2").arg(m_keyboard->requiredTestedCount()).arg(m_keyboard->requiredCount()));
        setMetric(QStringLiteral("totalKeys"), I18n::t("Keys in layout"),
                  QString::number(m_keyboard->totalCount()));
        setMetric(QStringLiteral("automatic"), QStringLiteral("AUTOMATICALLY_DETECTED"),
                  QString::number(m_keyboard->automaticCount()), {},
                  QStringLiteral("AUTOMATICALLY_DETECTED"));
        setMetric(QStringLiteral("userReported"), QStringLiteral("USER_REPORTED"),
                  QString::number(m_keyboard->userReportedCount()), {},
                  QStringLiteral("USER_REPORTED"));
        setMetric(QStringLiteral("notTested"), I18n::t("Not tested"),
                  QString::number(m_keyboard->notTestedCount()));
        setMetric(QStringLiteral("problematic"), I18n::t("Problematic"),
                  QString::number(m_keyboard->problematicCount()));
        setMetric(QStringLiteral("complete"), I18n::t("Layout requirements met"),
                  yesNo(m_keyboard->requiredComplete()));
        m_snapshot.mode = CollectionMode::Interactive;
    }

    if (m_touchpad != nullptr) {
        auto setFlag = [&](const QString &key, const QString &label, bool value) {
            for (Metric &item : m_snapshot.metrics) {
                if (item.key == key) {
                    item.value = yesNo(value);
                    return;
                }
            }
            Metric item;
            item.key = key;
            item.label = label;
            item.value = yesNo(value);
            item.source = QStringLiteral("interactive");
            item.available = true;
            m_snapshot.metrics << item;
        };
        setFlag(QStringLiteral("moved"), I18n::t("Cursor moved"), m_touchpad->moved());
        setFlag(QStringLiteral("left"), I18n::t("Left click"), m_touchpad->leftClicked());
        setFlag(QStringLiteral("right"), I18n::t("Right click"), m_touchpad->rightClicked());
        m_snapshot.mode = CollectionMode::Interactive;
    }

    if (m_moduleId == QStringLiteral("ports")) {
        m_snapshot.metrics.erase(std::remove_if(m_snapshot.metrics.begin(),
                                                m_snapshot.metrics.end(),
                                                [](const Metric &item) { return item.key.startsWith(QStringLiteral("port.")); }),
                                 m_snapshot.metrics.end());
        for (QPushButton *button : m_portButtons) {
            Metric item;
            item.key = QStringLiteral("port.") + button->property("portId").toString();
            item.label = button->property("portName").toString();
            item.value = button->property("portState").toString();
            item.source = QStringLiteral("manual");
            item.available = true;
            m_snapshot.metrics << item;
        }
        m_snapshot.mode = CollectionMode::Interactive;
    }

    if (m_manualDesign != nullptr && m_manualFull != nullptr) {
        const QString design = m_manualDesign->text().trimmed();
        const QString full = m_manualFull->text().trimmed();
        QString summary = QStringLiteral("design=%1; full=%2").arg(design, full);
        if (m_manualChargeLimit != nullptr) {
            const int limit = m_manualChargeLimit->currentData().toInt();
            if (limit >= 20 && limit <= 100) {
                summary += QStringLiteral("; chargelimit=%1").arg(limit);
            }
        }
        if (!design.isEmpty() || !full.isEmpty()
            || (m_manualChargeLimit != nullptr && m_manualChargeLimit->currentData().toInt() >= 20)) {
            m_snapshot.manualSummary = summary;
            m_snapshot.mode = CollectionMode::Mixed;
        }
    }

    if (m_moduleId == QStringLiteral("display") || m_moduleId == QStringLiteral("chassis")
        || m_moduleId == QStringLiteral("audio") || m_moduleId == QStringLiteral("camera")
        || m_moduleId == QStringLiteral("cooling")) {
        if (m_snapshot.manualSummary.isEmpty()) {
            m_snapshot.manualSummary = m_notes->toPlainText();
        }
        if (m_snapshot.mode == CollectionMode::Automatic) {
            m_snapshot.mode = CollectionMode::Manual;
        }
    }
}

void WizardPage::analyzeNow()
{
    m_result = m_engine->analyze(m_moduleId, m_snapshot);
}

QWidget *WizardPage::buildMetricsPanel()
{
    auto *box = new QFrame;
    box->setObjectName(QStringLiteral("Card"));
    auto *layout = new QVBoxLayout(box);
    if (m_snapshot.metrics.isEmpty()) {
        layout->addWidget(wrapped(I18n::t("No metrics yet."), QStringLiteral("Muted")));
    }
    for (const Metric &item : m_snapshot.metrics) {
        const QString value = item.unit.isEmpty() ? item.value : QStringLiteral("%1 %2").arg(item.value, item.unit);
        layout->addWidget(wrapped(QStringLiteral("%1: %2").arg(item.label, value)));
    }
    if (!m_snapshot.automaticMessage.isEmpty()) {
        layout->addWidget(wrapped(m_snapshot.automaticMessage, QStringLiteral("Muted")));
    }
    return box;
}

QWidget *WizardPage::buildInteractivePanel()
{
    auto *box = new QWidget;
    auto *layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);

    if (m_moduleId == QStringLiteral("keyboard")) {
        m_keyboard = new KeyboardWidget;
        m_keyboardProgress = new QProgressBar;
        m_keyboardProgress->setRange(0, 100);
        layout->addWidget(wrapped(I18n::t(
            "Press physical keys. RU/EN layout does not matter: the physical key counts, not the letter. "
            "Green — automatic press. Yellow — USER_REPORTED manual mark. "
            "The numpad and rare keys are optional if they are not on this keyboard.")));
        layout->addWidget(m_keyboardProgress);
        layout->addWidget(m_keyboard);
        connect(m_keyboard, &KeyboardWidget::progressChanged, this, [this](int percent) {
            if (m_keyboardProgress != nullptr) {
                m_keyboardProgress->setValue(percent);
                m_keyboardProgress->setFormat(I18n::t("Main keys: %1%").arg(percent));
            }
        });
        connect(m_keyboard, &KeyboardWidget::finished, this, [this]() {
            fillInteractiveMetrics();
            m_snapshot.userNotes = m_notes->toPlainText();
            analyzeNow();
            goToStep(WizardStep::Analyze);
        });
        m_keyboardProgress->setValue(0);
        m_keyboardProgress->setFormat(I18n::t("Main keys: 0%"));
    } else if (m_moduleId == QStringLiteral("display")) {
        auto *open = new QPushButton(I18n::t("Open color tests"));
        open->setObjectName(QStringLiteral("Primary"));
        layout->addWidget(wrapped(I18n::t("Fullscreen fields: white, black, red, green, blue, gray.")));
        layout->addWidget(open);
        connect(open, &QPushButton::clicked, this, [this]() {
            if (m_displayWindow == nullptr) {
                m_displayWindow = new DisplayTestWindow;
            }
            m_displayWindow->showFullScreen();
            m_displayWindow->raise();
            m_displayWindow->activateWindow();
        });
        auto *verdict = new QComboBox;
        verdict->addItems({I18n::t("Inspection not finished yet"),
                           I18n::t("No defects, condition is good"),
                           I18n::t("Backlight bleed or needs attention"),
                           I18n::t("Dead pixels, bands, or spots — problem")});
        layout->addWidget(verdict);
        connect(verdict, &QComboBox::currentTextChanged, this, [this](const QString &text) {
            m_snapshot.manualSummary = text;
        });
    } else if (m_moduleId == QStringLiteral("touchpad")) {
        m_touchpad = new TouchpadPad;
        layout->addWidget(m_touchpad);
    } else if (m_moduleId == QStringLiteral("ports")) {
        const QStringList ports = {
            I18n::t("USB left"),
            I18n::t("USB right"),
            QStringLiteral("USB-C"),
            I18n::t("HDMI / video out"),
            I18n::t("Audio jack"),
            I18n::t("Card reader"),
            QStringLiteral("Ethernet"),
            I18n::t("Charging port")
        };
        m_portButtons.clear();
        for (const QString &port : ports) {
            auto *row = new QHBoxLayout;
            auto *label = new QLabel(port);
            auto *button = new QPushButton(portStateNotChecked());
            button->setProperty("portId", port);
            button->setProperty("portName", port);
            button->setProperty("portState", portStateNotChecked());
            connect(button, &QPushButton::clicked, this, [button]() {
                const QString current = button->property("portState").toString();
                const QString next = cyclePortState(current);
                button->setProperty("portState", next);
                button->setText(next);
            });
            row->addWidget(label, 1);
            row->addWidget(button);
            layout->addLayout(row);
            m_portButtons << button;
        }
    } else if (m_moduleId == QStringLiteral("chassis")) {
        auto *verdict = new QComboBox;
        verdict->addItems({I18n::t("Inspection not finished yet"),
                           I18n::t("No defects, condition is good"),
                           I18n::t("Scratches or signs of use"),
                           I18n::t("Cracks, play, or broken hinges — problem")});
        layout->addWidget(wrapped(I18n::t(
            "After inspection pick a verdict. Scratches are signs of use, not an automatic «used» label.")));
        layout->addWidget(verdict);
        connect(verdict, &QComboBox::currentTextChanged, this, [this](const QString &text) {
            m_snapshot.manualSummary = text;
        });
    } else if (m_moduleId == QStringLiteral("battery")) {
        m_manualDesign = new QLineEdit;
        m_manualFull = new QLineEdit;
        m_manualDesign->setPlaceholderText(QStringLiteral("Design Capacity, mWh"));
        m_manualFull->setPlaceholderText(QStringLiteral("Full Charge Capacity, mWh"));
        layout->addWidget(wrapped(I18n::t(
            "If automation did not get capacities, enter them from the powercfg report. Wear is calculated only from these.")));
        layout->addWidget(m_manualDesign);
        layout->addWidget(m_manualFull);
        m_manualChargeLimit = new QComboBox;
        m_manualChargeLimit->addItem(I18n::t("Charge limit not set"), -1);
        m_manualChargeLimit->addItem(QStringLiteral("60%"), 60);
        m_manualChargeLimit->addItem(QStringLiteral("70%"), 70);
        m_manualChargeLimit->addItem(QStringLiteral("80%"), 80);
        m_manualChargeLimit->addItem(QStringLiteral("90%"), 90);
        m_manualChargeLimit->addItem(QStringLiteral("100%"), 100);
        layout->addWidget(wrapped(I18n::t(
            "If you know a charge limit from BIOS or a vendor utility, set it here. This is USER_REPORTED, not VERIFIED and not wear.")));
        layout->addWidget(m_manualChargeLimit);
    }

    return box;
}

void WizardPage::rebuildStep()
{
    IDiagnosticModule *module = m_engine->registry().find(m_moduleId);
    if (module == nullptr) {
        return;
    }

    while (QLayoutItem *item = m_dynamicLayout->takeAt(0)) {
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_keyboard = nullptr;
    m_touchpad = nullptr;
    m_manualDesign = nullptr;
    m_manualFull = nullptr;
    m_manualChargeLimit = nullptr;
    m_portButtons.clear();
    m_notes->setFocusPolicy(Qt::StrongFocus);
    m_nextStep->setFocusPolicy(Qt::StrongFocus);
    m_backStep->setFocusPolicy(Qt::StrongFocus);

    const DiagnosticGuide guide = module->guide();
    m_title->setText(module->title());
    m_stepLabel->setText(I18n::t("Step %1 of 6  •  %2")
                             .arg(static_cast<int>(m_step) + 1)
                             .arg(localizedWizardStepTitle(m_step)));
    m_demoBanner->setVisible(module->isDemonstration());
    m_demoBanner->setText(I18n::t(
        "Demonstration mode: the wizard works, but some automatic measurements are still being wired. "
        "The app does not show fake temperatures or random verdicts."));
    m_statusBadge->setStatus(m_result.moduleId.isEmpty() ? HealthStatus::NotChecked : m_result.status);
    m_notes->setVisible(m_step == WizardStep::Collect || m_step == WizardStep::Analyze || m_step == WizardStep::Continue);

    switch (m_step) {
    case WizardStep::What:
        m_body->setText(I18n::t("<b>%1</b><br><br>%2<br><br><b>Why this matters before purchase</b><br>%3")
                            .arg(guide.whatTitle, guide.whatBody, guide.whyBody));
        m_nextStep->setText(I18n::t("Next"));
        break;
    case WizardStep::How: {
        QString text = I18n::t("<b>What to do</b><ol>");
        for (const QString &step : guide.howSteps) {
            text += QStringLiteral("<li>%1</li>").arg(step);
        }
        text += QStringLiteral("</ol>");
        m_body->setText(text);
        m_nextStep->setText(I18n::t("Next"));
        break;
    }
    case WizardStep::Criteria: {
        QString text = I18n::t("<b>What counts as good</b><br>");
        for (const Criterion &criterion : guide.criteria) {
            text += QStringLiteral("<br><b>%1</b> — %2").arg(criterion.range, criterion.meaning);
        }
        text += I18n::t("<br><br>%1<br><br><b>Check limitations</b><br>%2")
                    .arg(guide.criteriaNote, guide.limitations);
        m_body->setText(text);
        m_nextStep->setText(I18n::t("Next"));
        break;
    }
    case WizardStep::Collect: {
        m_body->setText(I18n::t("<b>Getting the result</b><br>%1<br><br>%2")
                            .arg(guide.autoCollectHint, guide.manualHint));
        const bool keyboardTest = m_moduleId == QStringLiteral("keyboard");
        if (keyboardTest) {
            if (!m_snapshot.automaticAttempted) {
                m_snapshot = m_engine->collect(m_moduleId);
            }
            m_notes->setFocusPolicy(Qt::NoFocus);
            m_nextStep->setFocusPolicy(Qt::NoFocus);
            m_backStep->setFocusPolicy(Qt::NoFocus);
        } else {
            m_notes->setFocusPolicy(Qt::StrongFocus);
            m_nextStep->setFocusPolicy(Qt::StrongFocus);
            m_backStep->setFocusPolicy(Qt::StrongFocus);
            auto *collect = new QPushButton(I18n::t("Collect metrics automatically"));
            collect->setObjectName(QStringLiteral("Primary"));
            connect(collect, &QPushButton::clicked, this, &WizardPage::collectAutomatic);
            m_dynamicLayout->addWidget(collect);
        }
        m_dynamicLayout->addWidget(buildInteractivePanel());
        m_dynamicLayout->addWidget(buildMetricsPanel());
        m_nextStep->setText(keyboardTest ? I18n::t("Finish check")
                                         : I18n::t("Go to analysis"));
        break;
    }
    case WizardStep::Analyze:
        m_body->setText(I18n::t("<b>%1</b><br><br>%2<br><br>%3")
                            .arg(m_result.headline, m_result.summary, healthStatusHint(m_result.status)));
        m_dynamicLayout->addWidget(buildMetricsPanel());
        for (const QString &recommendation : m_result.recommendations) {
            m_dynamicLayout->addWidget(wrapped(QStringLiteral("• %1").arg(recommendation)));
        }
        m_nextStep->setText(I18n::t("Next"));
        break;
    case WizardStep::Continue: {
        m_body->setText(I18n::t("Section check complete. You can repeat it, continue, or return to the section list."));
        auto *repeat = new QPushButton(I18n::t("Repeat check"));
        auto *next = new QPushButton(I18n::t("Next check"));
        next->setObjectName(QStringLiteral("Primary"));
        auto *sections = new QPushButton(I18n::t("Back to sections"));
        m_dynamicLayout->addWidget(repeat);
        m_dynamicLayout->addWidget(next);
        m_dynamicLayout->addWidget(sections);
        connect(repeat, &QPushButton::clicked, this, [this]() { startModule(m_moduleId); });
        connect(sections, &QPushButton::clicked, this, &WizardPage::backToSectionsRequested);
        connect(next, &QPushButton::clicked, this, [this]() {
            const QString nextId = m_engine->nextModuleId(m_moduleId);
            if (nextId.isEmpty()) {
                emit reportRequested();
            } else {
                emit nextModuleRequested(nextId);
            }
        });
        m_nextStep->setVisible(false);
        m_backStep->setVisible(false);
        return;
    }
    case WizardStep::Count:
        break;
    }

    m_nextStep->setVisible(true);
    m_backStep->setVisible(true);
}

} // namespace lc