#include "UI/pages/SectionsPage.h"
#include "ManualDiagnostics/ManualDiagnostics.h"
#include "UI/widgets/StatusBadge.h"
#include "i18n/I18n.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace lc {

SectionsPage::SectionsPage(DiagnosticEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("← Back"));
    back->setObjectName(QStringLiteral("Back"));
    auto *title = new QLabel(I18n::t("Check sections"));
    title->setObjectName(QStringLiteral("PageTitle"));
    auto *manual = new QPushButton(I18n::t("Manual checks"));
    auto *report = new QPushButton(I18n::t("Final report"));
    report->setObjectName(QStringLiteral("Primary"));
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(title, 1);
    header->addWidget(manual);
    header->addWidget(report);

    auto *hint = new QLabel(I18n::t(
        "Automatic checks run on their own. Manual ones follow instructions with a GOOD / MEDIUM / BAD grade. "
        "A skipped check is not treated as healthy."));
    hint->setObjectName(QStringLiteral("Muted"));
    hint->setWordWrap(true);

    m_scanBar = new QFrame;
    m_scanBar->setObjectName(QStringLiteral("Card"));
    m_scanBar->setVisible(false);
    auto *scanLayout = new QVBoxLayout(m_scanBar);
    scanLayout->setContentsMargins(16, 12, 16, 12);
    m_scanLabel = new QLabel(I18n::t("Automatic diagnostics in progress…"));
    m_progress = new QProgressBar;
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_progress->setFormat(QStringLiteral("%p%"));
    m_cancel = new QPushButton(I18n::t("Cancel"));
    m_cancel->setObjectName(QStringLiteral("Ghost"));
    auto *scanRow = new QHBoxLayout;
    scanRow->addWidget(m_progress, 1);
    scanRow->addWidget(m_cancel);
    scanLayout->addWidget(m_scanLabel);
    scanLayout->addLayout(scanRow);

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *container = new QWidget;
    m_grid = new QGridLayout(container);
    m_grid->setSpacing(14);
    m_grid->setColumnStretch(0, 1);
    m_grid->setColumnStretch(1, 1);
    scroll->setWidget(container);

    root->addLayout(header);
    root->addWidget(hint);
    root->addWidget(m_scanBar);
    root->addWidget(scroll, 1);

    connect(back, &QPushButton::clicked, this, &SectionsPage::backRequested);
    connect(manual, &QPushButton::clicked, this, [this]() { emit manualRequested(QString()); });
    connect(report, &QPushButton::clicked, this, &SectionsPage::reportRequested);
    connect(m_cancel, &QPushButton::clicked, this, &SectionsPage::cancelRequested);

    refresh();
}

void SectionsPage::setProgress(int current, int total, const QString &message)
{
    m_scanBar->setVisible(true);
    const int safeTotal = qMax(1, total);
    m_progress->setRange(0, safeTotal);
    m_progress->setValue(qBound(0, current, safeTotal));
    m_scanLabel->setText(I18n::t("%1  •  %2 of %3").arg(message).arg(current).arg(safeTotal));
}

void SectionsPage::setScanActive(bool active)
{
    m_scanBar->setVisible(active);
    m_cancel->setEnabled(active);
    if (!active) {
        m_scanLabel->setText(I18n::t("Automatic diagnostics finished. Interactive sections can be done manually."));
    }
}

void SectionsPage::refresh()
{
    while (QLayoutItem *item = m_grid->takeAt(0)) {
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    const bool scanning = m_engine->isScanRunning();
    int index = 0;
    for (const auto &module : m_engine->registry().modules()) {
        if (module->checkKind() != CheckKind::Automatic) {
            continue;
        }
        if (!m_engine->moduleVisible(module->id())) {
            continue;
        }
        auto *card = new QFrame;
        card->setObjectName(QStringLiteral("Card"));
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 16, 16, 16);

        auto *top = new QHBoxLayout;
        auto *name = new QLabel(module->title());
        name->setStyleSheet(QStringLiteral("font-size:16px; font-weight:650;"));
        auto *badge = new StatusBadge;
        const auto result = m_engine->session().result(module->id());
        badge->setStatus(result ? result->status : HealthStatus::NotChecked);
        top->addWidget(name, 1);
        top->addWidget(badge);

        auto *description = new QLabel(module->shortDescription());
        description->setObjectName(QStringLiteral("Muted"));
        description->setWordWrap(true);
        auto *meta = new QLabel(QStringLiteral("AUTOMATIC"));
        meta->setStyleSheet(QStringLiteral("color:#5EE0A8;"));
        auto *headline = new QLabel(result ? result->headline : I18n::t("Not checked yet"));
        headline->setWordWrap(true);
        if (!result) {
            headline->setObjectName(QStringLiteral("Muted"));
        }

        auto *buttons = new QHBoxLayout;
        auto *open = new QPushButton(I18n::t("Details"));
        const QString id = module->id();
        connect(open, &QPushButton::clicked, this, [this, id]() { emit moduleRequested(id); });
        buttons->addWidget(open);
        auto *retry = new QPushButton(I18n::t("Retry"));
        retry->setEnabled(!scanning);
        connect(retry, &QPushButton::clicked, this, [this, id]() { emit retryRequested(id); });
        buttons->addWidget(retry);

        layout->addLayout(top);
        layout->addWidget(description);
        layout->addWidget(meta);
        layout->addWidget(headline);
        layout->addStretch();
        layout->addLayout(buttons);
        m_grid->addWidget(card, index / 2, index % 2);
        ++index;
    }

    for (const ManualTest &test : m_engine->visibleManualTests()) {
        auto *card = new QFrame;
        card->setObjectName(QStringLiteral("Card"));
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 16, 16, 16);
        auto *top = new QHBoxLayout;
        auto *name = new QLabel(test.title);
        name->setStyleSheet(QStringLiteral("font-size:16px; font-weight:650;"));
        auto *badge = new StatusBadge;
        const auto result = m_engine->session().result(test.id);
        badge->setStatus(result ? result->status : HealthStatus::NotChecked);
        top->addWidget(name, 1);
        top->addWidget(badge);
        auto *meta = new QLabel(QStringLiteral("MANUAL"));
        meta->setStyleSheet(QStringLiteral("color:#8CB4FF;"));
        auto *headline = new QLabel(result && result->userAssessed
                                        ? QStringLiteral("%1 — %2").arg(manualGradeLabel(result->manualGrade), result->headline)
                                        : I18n::t("Not tested. GOOD is not assigned automatically."));
        headline->setWordWrap(true);
        headline->setObjectName(QStringLiteral("Muted"));
        auto *open = new QPushButton(I18n::t("Open instructions"));
        open->setObjectName(QStringLiteral("Primary"));
        const QString id = test.id;
        connect(open, &QPushButton::clicked, this, [this, id]() { emit manualRequested(id); });
        layout->addLayout(top);
        layout->addWidget(meta);
        layout->addWidget(headline);
        layout->addStretch();
        layout->addWidget(open);
        m_grid->addWidget(card, index / 2, index % 2);
        ++index;
    }
}

} // namespace lc