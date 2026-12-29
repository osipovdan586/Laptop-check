#include "UI/widgets/PageHeader.h"

#include "UI/UiIcons.h"
#include "i18n/I18n.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace lc {

PageHeader::PageHeader(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);

    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);

    auto *back = new QPushButton(I18n::t("← Back"));
    back->setObjectName(QStringLiteral("Back"));
    back->setIcon(UiIcons::icon(QStringLiteral("back"), QColor(QStringLiteral("#9CA3AF")), 16));
    back->setCursor(Qt::PointingHandCursor);

    auto *titles = new QVBoxLayout;
    titles->setContentsMargins(0, 0, 0, 0);
    titles->setSpacing(4);
    m_title = new QLabel;
    m_title->setObjectName(QStringLiteral("PageTitle"));
    m_subtitle = new QLabel;
    m_subtitle->setObjectName(QStringLiteral("Muted"));
    m_subtitle->setWordWrap(true);
    titles->addWidget(m_title);
    titles->addWidget(m_subtitle);

    m_trailing = new QHBoxLayout;
    m_trailing->setContentsMargins(0, 0, 0, 0);
    m_trailing->setSpacing(10);
    m_trailing->setAlignment(Qt::AlignTop);

    row->addWidget(back, 0, Qt::AlignTop);
    row->addLayout(titles, 1);
    row->addLayout(m_trailing);
    root->addLayout(row);

    connect(back, &QPushButton::clicked, this, &PageHeader::backRequested);
}

void PageHeader::setTitle(const QString &title)
{
    m_title->setText(title);
}

void PageHeader::setSubtitle(const QString &subtitle)
{
    m_subtitle->setText(subtitle);
    m_subtitle->setVisible(!subtitle.isEmpty());
}

void PageHeader::addTrailing(QWidget *widget)
{
    m_trailing->addWidget(widget, 0, Qt::AlignTop);
}

} // namespace lc
