#include "UI/widgets/AppSidebar.h"

#include "UI/UiIcons.h"
#include "i18n/I18n.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace lc {
namespace {

const QColor kNavIdle(QStringLiteral("#9CA3AF"));
const QColor kNavActive(QStringLiteral("#3B82F6"));

} // namespace

AppSidebar::AppSidebar(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("Sidebar"));
    setFixedWidth(220);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 18, 14, 16);
    layout->setSpacing(6);

    auto *brand = new QWidget;
    auto *brandRow = new QHBoxLayout(brand);
    brandRow->setContentsMargins(4, 0, 4, 10);
    brandRow->setSpacing(10);
    auto *mark = new QLabel;
    mark->setPixmap(UiIcons::logoMark(36));
    mark->setFixedSize(36, 36);
    auto *names = new QVBoxLayout;
    names->setContentsMargins(0, 0, 0, 0);
    names->setSpacing(0);
    auto *title = new QLabel(QStringLiteral("LaptopCheck"));
    title->setStyleSheet(QStringLiteral("font-size:15px; font-weight:700; color:#F3F4F6;"));
    auto *hint = new QLabel(I18n::t("Pre-purchase diagnostics"));
    hint->setObjectName(QStringLiteral("Dim"));
    hint->setStyleSheet(QStringLiteral("font-size:11px; color:#6B7280;"));
    hint->setWordWrap(true);
    names->addWidget(title);
    names->addWidget(hint);
    brandRow->addWidget(mark, 0, Qt::AlignTop);
    brandRow->addLayout(names, 1);

    m_overview = makeNavButton(AppNav::Overview, QStringLiteral("overview"), I18n::t("Overview"));
    m_scan = makeNavButton(AppNav::Scan, QStringLiteral("scan"), I18n::t("Scan"));
    m_specs = makeNavButton(AppNav::Specs, QStringLiteral("specs"), I18n::t("Specs"));
    m_components = makeNavButton(AppNav::Components, QStringLiteral("components"), I18n::t("Components"));
    m_history = makeNavButton(AppNav::History, QStringLiteral("history"), I18n::t("History"));
    m_settings = makeNavButton(AppNav::Settings, QStringLiteral("settings"), I18n::t("Settings"));

    auto *local = new QFrame;
    local->setObjectName(QStringLiteral("LocalCard"));
    auto *localLayout = new QHBoxLayout(local);
    localLayout->setContentsMargins(10, 10, 10, 10);
    localLayout->setSpacing(8);
    auto *dot = new QLabel;
    dot->setPixmap(UiIcons::pixmap(QStringLiteral("dot"), QColor(QStringLiteral("#10B981")), 14));
    auto *localText = new QVBoxLayout;
    localText->setContentsMargins(0, 0, 0, 0);
    localText->setSpacing(1);
    auto *localTitle = new QLabel(I18n::t("Local only"));
    localTitle->setStyleSheet(QStringLiteral("font-weight:650; font-size:13px;"));
    auto *localHint = new QLabel(I18n::t("No cloud · no account"));
    localHint->setObjectName(QStringLiteral("Dim"));
    localHint->setStyleSheet(QStringLiteral("font-size:11px; color:#6B7280;"));
    localText->addWidget(localTitle);
    localText->addWidget(localHint);
    localLayout->addWidget(dot, 0, Qt::AlignTop);
    localLayout->addLayout(localText, 1);

    layout->addWidget(brand);
    layout->addSpacing(8);
    layout->addWidget(m_overview);
    layout->addWidget(m_scan);
    layout->addWidget(m_specs);
    layout->addWidget(m_components);
    layout->addWidget(m_history);
    layout->addWidget(m_settings);
    layout->addStretch();
    layout->addWidget(local);

    setActive(AppNav::Overview);
}

QPushButton *AppSidebar::makeNavButton(AppNav nav, const QString &iconName, const QString &text)
{
    auto *button = new QPushButton(text);
    button->setObjectName(QStringLiteral("Nav"));
    button->setCursor(Qt::PointingHandCursor);
    button->setIconSize(QSize(18, 18));
    button->setProperty("nav", static_cast<int>(nav));
    button->setProperty("iconName", iconName);
    connect(button, &QPushButton::clicked, this, [this, nav]() { emit navigate(nav); });
    return button;
}

void AppSidebar::setActive(AppNav nav)
{
    m_active = nav;
    restyleButtons();
}

void AppSidebar::restyleButtons()
{
    const QList<QPushButton *> buttons = {
        m_overview, m_scan, m_specs, m_components, m_history, m_settings
    };
    for (QPushButton *button : buttons) {
        const bool on = static_cast<AppNav>(button->property("nav").toInt()) == m_active;
        button->setProperty("active", on);
        button->setIcon(UiIcons::icon(button->property("iconName").toString(),
                                      on ? kNavActive : kNavIdle,
                                      18));
        button->style()->unpolish(button);
        button->style()->polish(button);
    }
}

} // namespace lc
