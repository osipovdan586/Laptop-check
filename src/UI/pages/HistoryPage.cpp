#include "UI/pages/HistoryPage.h"

#include <algorithm>

#include "UI/Theme.h"
#include "UI/UiIcons.h"
#include "UI/widgets/PageHeader.h"
#include "UI/widgets/ScanRow.h"
#include "i18n/I18n.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStyle>
#include <QVBoxLayout>

namespace lc {
namespace {

void styleSegment(QPushButton *button, bool on)
{
    button->setProperty("active", on);
    button->style()->unpolish(button);
    button->style()->polish(button);
}

QString groupHeading(const QDate &date)
{
    const QLocale locale = I18n::instance().locale();
    if (date == QDate::currentDate()) {
        return I18n::t("Today · %1", locale.toString(date, QStringLiteral("d MMMM yyyy")));
    }
    return QStringLiteral("%1  %2")
        .arg(locale.toString(date, QStringLiteral("d MMMM yyyy")),
             locale.toString(date, QStringLiteral("dddd")));
}

} // namespace

HistoryPage::HistoryPage(TestHistory *history, QWidget *parent)
    : QWidget(parent)
    , m_history(history)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    auto *header = new PageHeader;
    header->setTitle(I18n::t("Scan history"));
    header->setSubtitle(I18n::t("Completed scans on this computer. History stays on this device."));
    auto *neu = new QPushButton(I18n::t("New scan"));
    neu->setObjectName(QStringLiteral("Primary"));
    neu->setCursor(Qt::PointingHandCursor);
    header->addTrailing(neu);

    auto *filters = new QHBoxLayout;
    filters->setSpacing(10);

    auto *searchWrap = new QFrame;
    searchWrap->setObjectName(QStringLiteral("Inner"));
    auto *searchLayout = new QHBoxLayout(searchWrap);
    searchLayout->setContentsMargins(10, 0, 10, 0);
    searchLayout->setSpacing(8);
    auto *searchIcon = new QLabel;
    searchIcon->setPixmap(UiIcons::pixmap(QStringLiteral("search"), QColor(QStringLiteral("#6B7280")), 16));
    m_search = new QLineEdit;
    m_search->setPlaceholderText(I18n::t("Search by date or time..."));
    m_search->setFrame(false);
    m_search->setStyleSheet(QStringLiteral("QLineEdit { background: transparent; border: none; padding: 8px 0; }"));
    auto *shortcutHint = new QLabel(QStringLiteral("Ctrl+K"));
    shortcutHint->setObjectName(QStringLiteral("SoftBadge"));
    searchLayout->addWidget(searchIcon);
    searchLayout->addWidget(m_search, 1);
    searchLayout->addWidget(shortcutHint);

    m_all = new QPushButton;
    m_all->setObjectName(QStringLiteral("Segment"));
    m_all->setCheckable(true);
    m_all->setChecked(true);
    m_today = new QPushButton(I18n::t("Today"));
    m_today->setObjectName(QStringLiteral("Segment"));
    m_today->setCheckable(true);
    m_week = new QPushButton(I18n::t("This week"));
    m_week->setObjectName(QStringLiteral("Segment"));
    m_week->setCheckable(true);

    auto *group = new QButtonGroup(this);
    group->setExclusive(true);
    group->addButton(m_all);
    group->addButton(m_today);
    group->addButton(m_week);

    m_sort = new QComboBox;
    m_sort->addItem(I18n::t("Newest first"), QStringLiteral("newest"));
    m_sort->addItem(I18n::t("Oldest first"), QStringLiteral("oldest"));

    filters->addWidget(searchWrap, 1);
    filters->addWidget(m_all);
    filters->addWidget(m_today);
    filters->addWidget(m_week);
    filters->addWidget(m_sort);

    auto *panel = new QFrame;
    panel->setObjectName(QStringLiteral("ListPanel"));
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(4);

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *listHost = new QWidget;
    m_list = new QVBoxLayout(listHost);
    m_list->setContentsMargins(4, 4, 4, 4);
    m_list->setSpacing(2);
    scroll->setWidget(listHost);
    panelLayout->addWidget(scroll);

    root->addWidget(header);
    root->addLayout(filters);
    root->addWidget(panel, 1);

    auto *focusSearch = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
    connect(focusSearch, &QShortcut::activated, this, [this]() {
        m_search->setFocus(Qt::ShortcutFocusReason);
        m_search->selectAll();
    });
    connect(header, &PageHeader::backRequested, this, &HistoryPage::backRequested);
    connect(neu, &QPushButton::clicked, this, &HistoryPage::newScanRequested);
    connect(m_search, &QLineEdit::textChanged, this, &HistoryPage::rebuildList);
    connect(m_sort, &QComboBox::currentIndexChanged, this, &HistoryPage::rebuildList);
    connect(m_all, &QPushButton::clicked, this, [this]() { setFilter(Filter::All); });
    connect(m_today, &QPushButton::clicked, this, [this]() { setFilter(Filter::Today); });
    connect(m_week, &QPushButton::clicked, this, [this]() { setFilter(Filter::Week); });
    connect(m_history, &TestHistory::changed, this, &HistoryPage::refresh);
    refresh();
}

void HistoryPage::setDeviceType(DeviceType type)
{
    m_deviceType = type;
    rebuildList();
}

void HistoryPage::setFilter(Filter filter)
{
    m_filter = filter;
    styleSegment(m_all, filter == Filter::All);
    styleSegment(m_today, filter == Filter::Today);
    styleSegment(m_week, filter == Filter::Week);
    rebuildList();
}

QVector<HistoryEntry> HistoryPage::filteredEntries() const
{
    QVector<HistoryEntry> out;
    const QString query = m_search->text().trimmed();
    const QDate today = QDate::currentDate();
    const QDate weekStart = today.addDays(1 - today.dayOfWeek());
    for (const HistoryEntry &entry : m_history->entries()) {
        const QDate date = entry.timestamp.toLocalTime().date();
        if (m_filter == Filter::Today && date != today) {
            continue;
        }
        if (m_filter == Filter::Week && date < weekStart) {
            continue;
        }
        if (!query.isEmpty()) {
            const QString stamp = I18n::formatScanTimestamp(entry.timestamp);
            const QString clock = entry.timestamp.toLocalTime().toString(QStringLiteral("HH:mm"));
            if (!stamp.contains(query, Qt::CaseInsensitive) && !clock.contains(query, Qt::CaseInsensitive)) {
                continue;
            }
        }
        out.append(entry);
    }
    const bool newest = m_sort->currentData().toString() != QLatin1String("oldest");
    std::sort(out.begin(), out.end(), [newest](const HistoryEntry &left, const HistoryEntry &right) {
        return newest ? left.timestamp > right.timestamp : left.timestamp < right.timestamp;
    });
    return out;
}

void HistoryPage::refresh()
{
    m_all->setText(I18n::t("All (%1)").arg(m_history->entries().size()));
    setFilter(m_filter);
}

void HistoryPage::rebuildList()
{
    while (m_list->count() > 0) {
        QLayoutItem *item = m_list->takeAt(0);
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    const QVector<HistoryEntry> entries = filteredEntries();
    m_all->setText(I18n::t("All (%1)").arg(m_history->entries().size()));
    if (entries.isEmpty()) {
        auto *empty = new QLabel(m_history->entries().isEmpty() ? I18n::t("No scans yet.")
                                                                : I18n::t("No scans match these filters."));
        empty->setObjectName(QStringLiteral("Muted"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(80);
        m_list->addWidget(empty);
        m_list->addStretch();
        return;
    }

    const QString kind = m_deviceType == DeviceType::Desktop ? I18n::t("Desktop scan")
                                                            : I18n::t("Laptop scan");
    QDate current;
    QLabel *countLabel = nullptr;
    int groupCount = 0;
    bool firstRow = true;
    for (const HistoryEntry &entry : entries) {
        const QDate date = entry.timestamp.toLocalTime().date();
        if (date != current) {
            if (countLabel != nullptr) {
                countLabel->setText(QString::number(groupCount));
            }
            current = date;
            groupCount = 0;
            auto *heading = new QWidget;
            auto *headingRow = new QHBoxLayout(heading);
            headingRow->setContentsMargins(12, 12, 12, 6);
            auto *title = new QLabel(groupHeading(date));
            title->setStyleSheet(QStringLiteral("font-weight:650; color:#9CA3AF; font-size:12px;"));
            countLabel = new QLabel;
            countLabel->setObjectName(QStringLiteral("Dim"));
            Theme::applyTabularNums(countLabel);
            headingRow->addWidget(title, 1);
            headingRow->addWidget(countLabel);
            m_list->addWidget(heading);
        }
        auto *row = new ScanRow(entry, kind, firstRow);
        connect(row, &ScanRow::openReportRequested, this, &HistoryPage::openReportRequested);
        m_list->addWidget(row);
        ++groupCount;
        firstRow = false;
    }
    if (countLabel != nullptr) {
        countLabel->setText(QString::number(groupCount));
    }
    m_list->addStretch();
}

} // namespace lc
