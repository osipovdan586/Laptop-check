#include "UI/pages/WelcomePage.h"

#include "i18n/I18n.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPixmap>
#include <QStyle>
#include <QVBoxLayout>

namespace lc {

class DeviceChoiceCard : public QFrame {
    Q_OBJECT

public:
    DeviceChoiceCard(DeviceType type,
                     const QString &imagePath,
                     const QString &title,
                     const QString &body,
                     QWidget *parent = nullptr)
        : QFrame(parent)
        , m_type(type)
    {
        setObjectName(QStringLiteral("DeviceCard"));
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
        setFixedWidth(460);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(14, 14, 14, 18);
        layout->setSpacing(12);

        auto *photo = new QLabel;
        photo->setObjectName(QStringLiteral("DevicePhoto"));
        photo->setFixedHeight(220);
        photo->setAlignment(Qt::AlignCenter);
        QPixmap pixmap(imagePath);
        if (!pixmap.isNull()) {
            photo->setPixmap(pixmap.scaled(QSize(432, 220),
                                           Qt::KeepAspectRatioByExpanding,
                                           Qt::SmoothTransformation));
        } else {
            photo->setText(title);
        }

        auto *heading = new QLabel(title);
        heading->setStyleSheet(QStringLiteral("font-size:22px; font-weight:700;"));
        heading->setWordWrap(true);
        auto *text = new QLabel(body);
        text->setObjectName(QStringLiteral("Muted"));
        text->setWordWrap(true);

        layout->addWidget(photo);
        layout->addWidget(heading);
        layout->addWidget(text);
    }

signals:
    void chosen(DeviceType type);

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            setProperty("selected", true);
            style()->unpolish(this);
            style()->polish(this);
            emit chosen(m_type);
        }
        QFrame::mousePressEvent(event);
    }

    void enterEvent(QEnterEvent *event) override
    {
        setProperty("hovered", true);
        style()->unpolish(this);
        style()->polish(this);
        QFrame::enterEvent(event);
    }

    void leaveEvent(QEvent *event) override
    {
        setProperty("hovered", false);
        style()->unpolish(this);
        style()->polish(this);
        QFrame::leaveEvent(event);
    }

private:
    DeviceType m_type = DeviceType::Unset;
};

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(48, 40, 48, 40);
    root->setSpacing(18);

    auto *title = new QLabel(I18n::t("Welcome to LaptopCheck"));
    title->setObjectName(QStringLiteral("HeroTitle"));
    title->setAlignment(Qt::AlignHCenter);
    title->setWordWrap(true);

    auto *subtitle = new QLabel(I18n::t("What type of device do you want to diagnose?"));
    subtitle->setObjectName(QStringLiteral("HeroSubtitle"));
    subtitle->setAlignment(Qt::AlignHCenter);
    subtitle->setWordWrap(true);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(28);
    cards->addStretch();

    auto *laptop = new DeviceChoiceCard(
        DeviceType::Laptop,
        QStringLiteral(":/images/welcome_laptop.jpg"),
        I18n::t("Laptop"),
        I18n::t("For laptop diagnostics: battery, built-in screen, keyboard, touchpad, "
                "CPU, GPU, RAM, storage, cooling and other detected devices."));
    auto *desktop = new DeviceChoiceCard(
        DeviceType::Desktop,
        QStringLiteral(":/images/welcome_desktop.jpg"),
        I18n::t("Desktop PC"),
        I18n::t("For desktop diagnostics: CPU, GPU, RAM, storage, motherboard, cooling, "
                "connected monitors, keyboard and other peripherals. "
                "Power supply is checked only when reliable readings are available."));
    cards->addWidget(laptop);
    cards->addWidget(desktop);
    cards->addStretch();

    auto *hint = new QLabel(I18n::t("You can change the device type later in Settings. History and language are kept."));
    hint->setObjectName(QStringLiteral("Muted"));
    hint->setAlignment(Qt::AlignHCenter);
    hint->setWordWrap(true);

    root->addStretch();
    root->addWidget(title);
    root->addWidget(subtitle);
    root->addSpacing(12);
    root->addLayout(cards);
    root->addSpacing(8);
    root->addWidget(hint);
    root->addStretch();

    connect(laptop, &DeviceChoiceCard::chosen, this, &WelcomePage::deviceTypeChosen);
    connect(desktop, &DeviceChoiceCard::chosen, this, &WelcomePage::deviceTypeChosen);
}

} // namespace lc

#include "WelcomePage.moc"
