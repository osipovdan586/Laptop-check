#include "UI/pages/ComponentsPage.h"

#include "i18n/I18n.h"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <functional>

namespace lc {
namespace {

QStringList inventoryGroupOrder()
{
    return {
        I18n::t("Main components"),
        I18n::t("Screen and input devices"),
        I18n::t("Audio"),
        I18n::t("Network and connectivity"),
        I18n::t("Power and cooling"),
        I18n::t("Additional components"),
    };
}

class DeviceCard : public QFrame {
public:
    DeviceCard(const InventoryCard &card, std::function<void()> onClick, QWidget *parent = nullptr)
        : QFrame(parent)
        , m_onClick(std::move(onClick))
    {
        setObjectName(QStringLiteral("Card"));
        setCursor(Qt::PointingHandCursor);
        setFixedWidth(260);
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(14, 12, 14, 12);
        layout->setSpacing(4);
        auto *kind = new QLabel(card.categoryTitle);
        kind->setObjectName(QStringLiteral("Muted"));
        auto *model = new QLabel(card.name);
        model->setWordWrap(true);
        model->setStyleSheet(QStringLiteral("font-weight:650; font-size:15px;"));
        QString subtitle;
        if (card.ratingApplicable) {
            subtitle = QStringLiteral("%1 — %2").arg(marketTierLabel(card.tier), marketTierTitle(card.tier));
        } else if (!card.manufacturer.isEmpty()) {
            subtitle = card.manufacturer;
        } else {
            subtitle = I18n::t("Detected; performance rating does not apply");
        }
        auto *meta = new QLabel(subtitle);
        meta->setWordWrap(true);
        meta->setStyleSheet(QStringLiteral("color:%1; font-weight:700;")
                                .arg(card.ratingApplicable ? marketTierColor(card.tier)
                                                           : QStringLiteral("#8CB4FF")));
        layout->addWidget(kind);
        layout->addWidget(model);
        layout->addWidget(meta);
        if (!card.facts.isEmpty()) {
            auto *fact = new QLabel(card.facts.first());
            fact->setObjectName(QStringLiteral("Muted"));
            fact->setWordWrap(true);
            layout->addWidget(fact);
        }
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_onClick) {
            m_onClick();
        }
        QFrame::mousePressEvent(event);
    }

private:
    std::function<void()> m_onClick;
};

QFrame *makeTierRow(MarketTier tier,
                    const QVector<InventoryCard> &cards,
                    const std::function<void(const InventoryCard &)> &onCard)
{
    QVector<InventoryCard> matched;
    for (const InventoryCard &card : cards) {
        if (card.ratingApplicable && card.tier == tier) {
            matched << card;
        }
    }
    auto *row = new QFrame;
    row->setObjectName(QStringLiteral("Card"));
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(10);

    auto *badge = new QLabel(marketTierLabel(tier));
    badge->setAlignment(Qt::AlignCenter);
    badge->setFixedSize(56, 56);
    badge->setStyleSheet(QStringLiteral(
        "background:%1; color:#10141B; border-radius:14px; font-size:22px; font-weight:800;")
                             .arg(marketTierColor(tier)));
    auto *caption = new QLabel(QStringLiteral("%1 — %2").arg(marketTierLabel(tier), marketTierTitle(tier)));
    caption->setObjectName(QStringLiteral("Muted"));
    caption->setWordWrap(true);
    caption->setFixedWidth(140);
    auto *badgeCol = new QVBoxLayout;
    badgeCol->addWidget(badge, 0, Qt::AlignLeft);
    badgeCol->addWidget(caption);
    badgeCol->addStretch();
    layout->addLayout(badgeCol);

    auto *cardsHost = new QWidget;
    auto *cardsLayout = new QHBoxLayout(cardsHost);
    cardsLayout->setContentsMargins(0, 0, 0, 0);
    cardsLayout->setSpacing(10);
    if (matched.isEmpty()) {
        auto *empty = new QLabel(I18n::t("No components at this tier"));
        empty->setObjectName(QStringLiteral("Muted"));
        empty->setWordWrap(true);
        cardsLayout->addWidget(empty);
    } else {
        for (const InventoryCard &card : matched) {
            cardsLayout->addWidget(new DeviceCard(card, [onCard, card]() { onCard(card); }));
        }
    }
    cardsLayout->addStretch();
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFixedHeight(130);
    scroll->setWidget(cardsHost);
    layout->addWidget(scroll, 1);
    return row;
}

QFrame *makeGroup(const QString &title,
                  const QVector<InventoryCard> &cards,
                  const std::function<void(const InventoryCard &)> &onCard)
{
    auto *group = new QFrame;
    group->setObjectName(QStringLiteral("Card"));
    auto *layout = new QVBoxLayout(group);
    layout->setContentsMargins(14, 12, 14, 12);
    auto *heading = new QLabel(title);
    heading->setStyleSheet(QStringLiteral("font-size:16px; font-weight:700;"));
    layout->addWidget(heading);
    auto *wrap = new QHBoxLayout;
    wrap->setSpacing(10);
    for (const InventoryCard &card : cards) {
        wrap->addWidget(new DeviceCard(card, [onCard, card]() { onCard(card); }));
    }
    wrap->addStretch();
    auto *host = new QWidget;
    host->setLayout(wrap);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumHeight(150);
    scroll->setWidget(host);
    layout->addWidget(scroll);
    return group;
}

} // namespace

ComponentsPage::ComponentsPage(DiagnosticEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("← Back"));
    back->setObjectName(QStringLiteral("Back"));
    auto *title = new QLabel(I18n::t("Components"));
    title->setObjectName(QStringLiteral("PageTitle"));
    auto *reload = new QPushButton(I18n::t("Detect again"));
    auto *update = new QPushButton(I18n::t("Update database"));
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(title, 1);
    header->addWidget(reload);
    header->addWidget(update);

    m_dateLabel = new QLabel;
    m_dateLabel->setObjectName(QStringLiteral("Muted"));
    m_dateLabel->setWordWrap(true);
    m_status = new QLabel(I18n::t(
        "Full inventory of detected hardware. Tier S–F is market relevance "
        "only for components with a rating methodology. Keyboards, cameras, and similar devices "
        "are shown without a gaming tier. A missing device is not treated as a fault."));
    m_status->setWordWrap(true);
    m_status->setObjectName(QStringLiteral("Muted"));

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *host = new QWidget;
    m_board = new QVBoxLayout(host);
    m_board->setSpacing(10);
    m_board->addStretch();
    scroll->setWidget(host);

    root->addLayout(header);
    root->addWidget(m_dateLabel);
    root->addWidget(m_status);
    root->addWidget(scroll, 1);

    connect(back, &QPushButton::clicked, this, &ComponentsPage::backRequested);
    connect(reload, &QPushButton::clicked, this, &ComponentsPage::requestHardware);
    connect(update, &QPushButton::clicked, this, &ComponentsPage::updateCatalog);
    connect(&m_updater, &HardwareTierUpdater::finished, this, [this](bool ok, const QString &message) {
        m_catalogWarning = message;
        m_catalog = m_updater.loadBest(&m_catalogWarning);
        rebuild();
        m_status->setText(ok ? message
                             : I18n::t("%1 The local database was not replaced with made-up numbers.").arg(message));
    });
}

void ComponentsPage::start()
{
    m_catalog = m_updater.loadBest(&m_catalogWarning);
    if (m_engine->session().hardware().collected) {
        refreshFromSession();
        return;
    }
    rebuild();
    requestHardware();
}

void ComponentsPage::refreshFromSession()
{
    m_catalog = m_updater.loadBest(&m_catalogWarning);
    m_report = HardwareTierAnalyzer(m_catalog).analyze(m_engine->session().hardware());
    m_cards = HardwareInventory::build(m_engine->session().hardware(), m_report);
    rebuild();
}

void ComponentsPage::requestHardware()
{
    if (m_engine->isScanRunning()) {
        refreshFromSession();
        return;
    }
    m_status->setText(I18n::t("Reading components from Windows…"));
    m_engine->refreshHardwareAsync();
}

void ComponentsPage::updateCatalog()
{
    m_status->setText(I18n::t("Checking for catalog updates…"));
    m_updater.refresh(m_catalog);
}

void ComponentsPage::rebuild()
{
    while (m_board->count() > 1) {
        QLayoutItem *item = m_board->takeAt(0);
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    QString dateText;
    if (m_report.catalogDate.isValid()) {
        dateText = I18n::t("Rating freshness: %1 (%2). Devices found: %3.")
                       .arg(m_report.catalogDate.toString(QStringLiteral("dd.MM.yyyy")),
                            m_report.catalogOrigin.isEmpty() ? I18n::t("local database")
                                                             : m_report.catalogOrigin)
                       .arg(m_cards.size());
    } else if (m_catalog.asOf().isValid()) {
        dateText = I18n::t("Rating freshness: %1 (%2).")
                       .arg(m_catalog.asOf().toString(QStringLiteral("dd.MM.yyyy")), m_catalog.origin());
    } else {
        dateText = I18n::t("Catalog date unknown. Ratings are not claimed as updated today.");
    }
    if (m_report.catalogStale && !m_report.staleWarning.isEmpty()) {
        dateText += QLatin1Char(' ') + m_report.staleWarning;
    } else if (!m_catalogWarning.isEmpty()) {
        dateText += QLatin1Char(' ') + m_catalogWarning;
    }
    m_dateLabel->setText(dateText);
    m_dateLabel->setStyleSheet(m_report.catalogStale ? QStringLiteral("color:#F5C15A;") : QString());

    const auto openCard = [this](const InventoryCard &card) { showDetails(card); };
    const QVector<MarketTier> order = {
        MarketTier::S, MarketTier::A, MarketTier::B, MarketTier::C,
        MarketTier::D, MarketTier::E, MarketTier::F
    };
    auto *tierCaption = new QLabel(I18n::t("Market relevance tier list"));
    tierCaption->setStyleSheet(QStringLiteral("font-weight:700;"));
    m_board->insertWidget(m_board->count() - 1, tierCaption);
    for (MarketTier tier : order) {
        m_board->insertWidget(m_board->count() - 1, makeTierRow(tier, m_cards, openCard));
    }

    if (!m_engine->session().hardware().collected) {
        auto *wait = new QLabel(I18n::t(
            "Components have not been read yet. Press «Detect again» or run a scan first. "
            "Components without a rating method appear below, outside the tier list."));
        wait->setWordWrap(true);
        wait->setObjectName(QStringLiteral("Muted"));
        m_board->insertWidget(m_board->count() - 1, wait);
        return;
    }

    for (const QString &group : inventoryGroupOrder()) {
        QVector<InventoryCard> items;
        for (const InventoryCard &card : m_cards) {
            if (card.groupTitle == group) {
                items << card;
            }
        }
        if (!items.isEmpty()) {
            m_board->insertWidget(m_board->count() - 1, makeGroup(group, items, openCard));
        }
    }
}

void ComponentsPage::showDetails(const InventoryCard &card)
{
    QDialog dialog(this);
    dialog.setWindowTitle(card.categoryTitle);
    dialog.resize(580, 520);
    auto *layout = new QVBoxLayout(&dialog);
    auto *title = new QLabel(card.name);
    title->setObjectName(QStringLiteral("PageTitle"));
    title->setWordWrap(true);
    QString tierText;
    if (card.ratingApplicable) {
        tierText = QStringLiteral("%1 — %2").arg(marketTierLabel(card.tier), marketTierTitle(card.tier));
    } else {
        tierText = I18n::t("Detected. Performance rating does not apply to this device class.");
    }
    auto *tier = new QLabel(tierText);
    tier->setStyleSheet(QStringLiteral("color:%1; font-size:18px; font-weight:700;")
                            .arg(card.ratingApplicable ? marketTierColor(card.tier) : QStringLiteral("#8CB4FF")));
    QString bodyText;
    if (!card.manufacturer.isEmpty()) {
        bodyText += I18n::t("Manufacturer: %1\n").arg(card.manufacturer);
    }
    if (!card.model.isEmpty() && card.model != card.name) {
        bodyText += I18n::t("Model: %1\n").arg(card.model);
    }
    if (!card.facts.isEmpty()) {
        bodyText += I18n::t("\nSpecifications\n• %1\n").arg(card.facts.join(QStringLiteral("\n• ")));
    }
    bodyText += I18n::t("\nDetection source: %1\n").arg(card.source);
    if (card.ratingApplicable) {
        bodyText += I18n::t("\nRating explanation\n%1\n\nCompared to modern alternatives\n%2\n\n"
                            "Suitable tasks\n%3\n\nRelevance in 2026\n%4\n\nRating basis\n%5")
                        .arg(card.rating.explanation,
                             card.rating.relativePerformance,
                             card.rating.tasks,
                             card.rating.relevance2026,
                             card.rating.evidence);
    } else {
        bodyText += I18n::t(
            "\nThis is a detected device. A gaming tier is not assigned because "
            "there is no market performance methodology for this class.");
    }
    bodyText += I18n::t(
        "\n\nA device missing from the list means it was not detected, not that it is faulty.");
    auto *body = new QLabel(bodyText);
    body->setWordWrap(true);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *close = new QPushButton(I18n::t("Close"));
    close->setObjectName(QStringLiteral("Primary"));
    layout->addWidget(title);
    layout->addWidget(tier);
    layout->addWidget(body, 1);
    layout->addWidget(close, 0, Qt::AlignRight);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

} // namespace lc