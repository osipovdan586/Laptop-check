#include "UI/widgets/ScanRow.h"

#include "UI/Theme.h"
#include "UI/UiIcons.h"
#include "i18n/I18n.h"

#include <QDate>
#include <QEnterEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace lc {

ScanRow::ScanRow(const HistoryEntry &entry,
                 const QString &kindTitle,
                 bool highlighted,
                 QWidget *parent)
    : QFrame(parent)
    , m_id(entry.id)
{
    setObjectName(QStringLiteral("ScanRow"));
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setProperty("active", highlighted);
    style()->unpolish(this);
    style()->polish(this);

    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(12, 10, 12, 10);
    row->setSpacing(12);

    auto *iconWrap = new QFrame;
    iconWrap->setObjectName(QStringLiteral("Inner"));
    iconWrap->setFixedSize(40, 40);
    auto *iconLayout = new QHBoxLayout(iconWrap);
    iconLayout->setContentsMargins(0, 0, 0, 0);
    auto *icon = new QLabel;
    icon->setAlignment(Qt::AlignCenter);
    icon->setPixmap(UiIcons::pixmap(QStringLiteral("file"), QColor(QStringLiteral("#9CA3AF")), 18));
    iconLayout->addWidget(icon);

    auto *text = new QVBoxLayout;
    text->setContentsMargins(0, 0, 0, 0);
    text->setSpacing(2);
    auto *title = new QLabel(kindTitle);
    title->setStyleSheet(QStringLiteral("font-weight:650;"));
    auto *when = new QLabel(I18n::formatScanTimestamp(entry.timestamp));
    when->setObjectName(QStringLiteral("Dim"));
    when->setStyleSheet(QStringLiteral("font-size:12px; color:#6B7280;"));
    Theme::applyTabularNums(when);
    text->addWidget(title);
    text->addWidget(when);

    auto *today = new QLabel(I18n::t("Today"));
    today->setObjectName(QStringLiteral("SoftBadge"));
    today->setVisible(entry.timestamp.date() == QDate::currentDate());

    auto *machine = new QLabel(I18n::t("This computer"));
    machine->setObjectName(QStringLiteral("SoftBadge"));

    auto *clock = new QLabel(entry.timestamp.toLocalTime().toString(QStringLiteral("HH:mm")));
    clock->setObjectName(QStringLiteral("Dim"));
    Theme::applyTabularNums(clock);

    auto *open = new QPushButton(I18n::t("Open report →"));
    open->setObjectName(QStringLiteral("RowAction"));
    open->setProperty("primary", highlighted);
    open->setCursor(Qt::PointingHandCursor);
    open->style()->unpolish(open);
    open->style()->polish(open);

    auto *more = new QPushButton;
    more->setObjectName(QStringLiteral("IconBtn"));
    more->setIcon(UiIcons::icon(QStringLiteral("more"), QColor(QStringLiteral("#9CA3AF")), 16));
    more->setFixedSize(32, 32);
    more->setCursor(Qt::PointingHandCursor);

    row->addWidget(iconWrap, 0, Qt::AlignVCenter);
    row->addLayout(text, 1);
    row->addWidget(today, 0, Qt::AlignVCenter);
    row->addWidget(machine, 0, Qt::AlignVCenter);
    row->addWidget(clock, 0, Qt::AlignVCenter);
    row->addWidget(open, 0, Qt::AlignVCenter);
    row->addWidget(more, 0, Qt::AlignVCenter);

    connect(open, &QPushButton::clicked, this, [this]() { emit openReportRequested(m_id); });
    connect(more, &QPushButton::clicked, this, [this, more]() {
        QMenu menu(this);
        menu.addAction(I18n::t("Open report"), this, [this]() { emit openReportRequested(m_id); });
        menu.exec(more->mapToGlobal(QPoint(0, more->height())));
    });
}

void ScanRow::enterEvent(QEnterEvent *event)
{
    if (!property("active").toBool()) {
        setProperty("hovered", true);
        style()->unpolish(this);
        style()->polish(this);
    }
    QFrame::enterEvent(event);
}

void ScanRow::leaveEvent(QEvent *event)
{
    setProperty("hovered", false);
    style()->unpolish(this);
    style()->polish(this);
    QFrame::leaveEvent(event);
}

void ScanRow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit openReportRequested(m_id);
    }
    QFrame::mousePressEvent(event);
}

} // namespace lc
