#include "UI/pages/HomePage.h"

#include "i18n/I18n.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace lc {

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *sidebar = new QFrame;
    sidebar->setObjectName(QStringLiteral("Sidebar"));
    sidebar->setFixedWidth(280);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(24, 28, 24, 28);
    sideLayout->setSpacing(12);

    auto *logo = new QLabel(QStringLiteral("LaptopCheck"));
    logo->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 700; color: #F4F7FB;"));
    auto *logoHint = new QLabel(I18n::t("Pre-purchase diagnostics"));
    logoHint->setObjectName(QStringLiteral("Muted"));

    auto *startButton = new QPushButton(I18n::t("Scan"));
    startButton->setObjectName(QStringLiteral("Primary"));
    auto *infoButton = new QPushButton(I18n::t("Laptop information"));
    auto *componentsButton = new QPushButton(I18n::t("Components"));
    auto *historyButton = new QPushButton(I18n::t("Scan History"));
    auto *settingsButton = new QPushButton(I18n::t("Settings"));

    sideLayout->addWidget(logo);
    sideLayout->addWidget(logoHint);
    sideLayout->addSpacing(24);
    sideLayout->addWidget(startButton);
    sideLayout->addWidget(infoButton);
    sideLayout->addWidget(componentsButton);
    sideLayout->addWidget(historyButton);
    sideLayout->addWidget(settingsButton);
    sideLayout->addStretch();

    auto *version = new QLabel(I18n::t("Local check • no cloud"));
    version->setObjectName(QStringLiteral("Muted"));
    sideLayout->addWidget(version);

    auto *hero = new QWidget;
    auto *heroLayout = new QVBoxLayout(hero);
    heroLayout->setContentsMargins(56, 48, 56, 48);
    heroLayout->addStretch();

    m_warning = new QLabel;
    m_warning->setObjectName(QStringLiteral("ProfileWarning"));
    m_warning->setWordWrap(true);
    m_warning->setVisible(false);

    auto *eyebrow = new QLabel(I18n::t("AUTOMATIC DIAGNOSTICS  •  COMPONENT TIER LIST"));
    eyebrow->setStyleSheet(QStringLiteral("color:#8CB4FF; letter-spacing: 1px; font-weight: 650;"));
    eyebrow->setWordWrap(true);
    m_title = new QLabel(I18n::t("Check your laptop before you buy"));
    m_title->setObjectName(QStringLiteral("HeroTitle"));
    m_title->setWordWrap(true);
    m_title->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_subtitle = new QLabel(I18n::t(
        "The app first collects available Windows data. Then you inspect the screen, keyboard, "
        "audio, camera, ports and chassis and grade them GOOD, MEDIUM or BAD."));
    m_subtitle->setObjectName(QStringLiteral("HeroSubtitle"));
    m_subtitle->setWordWrap(true);
    m_subtitle->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(16);
    const QStringList cardTitles = {
        I18n::t("Clear steps"),
        I18n::t("Honest data"),
        I18n::t("Final report")
    };
    const QStringList cardTexts = {
        I18n::t("Each check explains what to do and what a normal result looks like."),
        I18n::t("The app does not invent temperatures or mark a part healthy without a check."),
        I18n::t("After diagnostics you can save a PDF with results, notes and recommendations.")
    };
    for (int i = 0; i < cardTitles.size(); ++i) {
        auto *card = new QFrame;
        card->setObjectName(QStringLiteral("Card"));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 18, 18, 18);
        auto *cardTitle = new QLabel(cardTitles[i]);
        cardTitle->setStyleSheet(QStringLiteral("font-size:16px; font-weight:650;"));
        auto *cardText = new QLabel(cardTexts[i]);
        cardText->setObjectName(QStringLiteral("Muted"));
        cardText->setWordWrap(true);
        cardLayout->addWidget(cardTitle);
        cardLayout->addWidget(cardText);
        cards->addWidget(card);
    }

    heroLayout->addWidget(m_warning);
    heroLayout->addSpacing(8);
    heroLayout->addWidget(eyebrow);
    heroLayout->addSpacing(12);
    heroLayout->addWidget(m_title);
    heroLayout->addSpacing(10);
    heroLayout->addWidget(m_subtitle);
    heroLayout->addSpacing(28);
    heroLayout->addLayout(cards);
    heroLayout->addStretch();

    root->addWidget(sidebar);
    root->addWidget(hero, 1);

    connect(startButton, &QPushButton::clicked, this, &HomePage::startCheckRequested);
    connect(infoButton, &QPushButton::clicked, this, &HomePage::hardwareInfoRequested);
    connect(componentsButton, &QPushButton::clicked, this, &HomePage::componentsRequested);
    connect(historyButton, &QPushButton::clicked, this, &HomePage::historyRequested);
    connect(settingsButton, &QPushButton::clicked, this, &HomePage::settingsRequested);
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
            "The app first collects available Windows data. Then you inspect the screen, keyboard, "
            "audio, camera, ports and chassis and grade them GOOD, MEDIUM or BAD."));
    }
}

void HomePage::setProfileWarning(const QString &text)
{
    m_warning->setText(text);
    m_warning->setVisible(!text.trimmed().isEmpty());
}

} // namespace lc
