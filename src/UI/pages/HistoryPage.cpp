#include "UI/pages/HistoryPage.h"

#include "i18n/I18n.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace lc {

HistoryPage::HistoryPage(TestHistory *history, QWidget *parent)
    : QWidget(parent)
    , m_history(history)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("Back"));
    auto *title = new QLabel(I18n::t("Scan History"));
    title->setObjectName(QStringLiteral("PageTitle"));
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(title, 1);

    auto *hint = new QLabel(I18n::t("Completed laptop scans on this computer. History stays on this device."));
    hint->setObjectName(QStringLiteral("Muted"));
    hint->setWordWrap(true);

    m_list = new QListWidget;
    root->addLayout(header);
    root->addWidget(hint);
    root->addWidget(m_list, 1);

    connect(back, &QPushButton::clicked, this, &HistoryPage::backRequested);
    connect(m_history, &TestHistory::changed, this, &HistoryPage::refresh);
    refresh();
}

void HistoryPage::refresh()
{
    m_list->clear();
    if (m_history->entries().isEmpty()) {
        m_list->addItem(I18n::t("No scans yet."));
        return;
    }

    for (const HistoryEntry &entry : m_history->entries()) {
        m_list->addItem(I18n::t("Laptop scan — %1", I18n::formatScanTimestamp(entry.timestamp)));
    }
}

} // namespace lc
