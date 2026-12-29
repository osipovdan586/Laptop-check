#include "UI/pages/SettingsPage.h"

#include "i18n/I18n.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <optional>

namespace lc {

SettingsPage::SettingsPage(AppSettings *settings, QWidget *parent)
    : QWidget(parent)
    , m_settings(settings)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("← Back"));
    back->setObjectName(QStringLiteral("Back"));
    auto *title = new QLabel(I18n::t("Settings"));
    title->setObjectName(QStringLiteral("PageTitle"));
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(title, 1);

    auto *languageLabel = new QLabel(I18n::t("Language"));
    auto *languageCombo = new QComboBox;
    const QList<AppLanguage> languages = {
        AppLanguage::English,
        AppLanguage::French,
        AppLanguage::Arabic,
        AppLanguage::Portuguese,
        AppLanguage::Polish,
    };
    for (AppLanguage language : languages) {
        languageCombo->addItem(I18n::nativeLanguageName(language), static_cast<int>(language));
    }
    languageCombo->blockSignals(true);
    {
        const int index = languageCombo->findData(static_cast<int>(m_settings->language()));
        languageCombo->setCurrentIndex(index >= 0 ? index : 0);
    }
    languageCombo->blockSignals(false);

    auto *deviceLabel = new QLabel(I18n::t("Device Type"));
    auto *deviceCombo = new QComboBox;
    deviceCombo->addItem(I18n::t("Laptop"), static_cast<int>(DeviceType::Laptop));
    deviceCombo->addItem(I18n::t("Desktop PC"), static_cast<int>(DeviceType::Desktop));
    deviceCombo->blockSignals(true);
    {
        const DeviceType type = m_settings->hasDeviceType() ? m_settings->deviceType() : DeviceType::Laptop;
        const int index = deviceCombo->findData(static_cast<int>(type));
        deviceCombo->setCurrentIndex(index >= 0 ? index : 0);
    }
    deviceCombo->blockSignals(false);
    auto *deviceHint = new QLabel(I18n::t(
        "Changes which diagnostic checks are offered. Detected hardware is never hidden, "
        "and scan history is kept."));
    deviceHint->setWordWrap(true);
    deviceHint->setObjectName(QStringLiteral("Muted"));

    auto *animations = new QCheckBox(I18n::t("Smooth interface animations"));
    animations->setChecked(m_settings->animationsEnabled());
    auto *confirm = new QCheckBox(I18n::t("Confirm before exiting the app"));
    confirm->setChecked(m_settings->confirmExit());

    auto *pathLabel = new QLabel(I18n::t("Folder for PDF reports"));
    auto *pathRow = new QHBoxLayout;
    auto *pathEdit = new QLineEdit(m_settings->reportsDirectory());
    auto *browse = new QPushButton(I18n::t("Browse"));
    pathRow->addWidget(pathEdit, 1);
    pathRow->addWidget(browse);

    auto *limitLabel = new QLabel(I18n::t("Charge limit (if known)"));
    auto *limitHint = new QLabel(I18n::t(
        "Set the limit from BIOS or the manufacturer utility if the app did not detect it. "
        "This is USER_REPORTED, not VERIFIED. The charge limit is not counted as battery wear."));
    limitHint->setWordWrap(true);
    limitHint->setObjectName(QStringLiteral("Muted"));
    auto *limitRow = new QHBoxLayout;
    auto *limitCombo = new QComboBox;
    limitCombo->addItem(I18n::t("Auto-detect"), -1);
    limitCombo->addItem(QStringLiteral("60%"), 60);
    limitCombo->addItem(QStringLiteral("70%"), 70);
    limitCombo->addItem(QStringLiteral("80%"), 80);
    limitCombo->addItem(QStringLiteral("90%"), 90);
    limitCombo->addItem(QStringLiteral("100%"), 100);
    limitCombo->addItem(I18n::t("Other"), 0);
    auto *limitSpin = new QSpinBox;
    limitSpin->setRange(20, 100);
    limitSpin->setSuffix(QStringLiteral("%"));
    limitSpin->setValue(80);
    const std::optional<int> savedLimit = m_settings->userChargeLimitPercent();
    if (!savedLimit.has_value()) {
        limitCombo->setCurrentIndex(0);
        limitSpin->setEnabled(false);
    } else if (*savedLimit == 60 || *savedLimit == 70 || *savedLimit == 80
               || *savedLimit == 90 || *savedLimit == 100) {
        const int index = limitCombo->findData(*savedLimit);
        limitCombo->setCurrentIndex(index >= 0 ? index : 0);
        limitSpin->setValue(*savedLimit);
        limitSpin->setEnabled(false);
    } else {
        limitCombo->setCurrentIndex(limitCombo->findData(0));
        limitSpin->setValue(*savedLimit);
        limitSpin->setEnabled(true);
    }
    limitRow->addWidget(limitCombo, 1);
    limitRow->addWidget(limitSpin);

    auto applyLimit = [this, limitCombo, limitSpin]() {
        const int data = limitCombo->currentData().toInt();
        if (data == -1) {
            limitSpin->setEnabled(false);
            m_settings->setUserChargeLimitPercent(std::nullopt);
            return;
        }
        if (data == 0) {
            limitSpin->setEnabled(true);
            m_settings->setUserChargeLimitPercent(limitSpin->value());
            return;
        }
        limitSpin->setEnabled(false);
        m_settings->setUserChargeLimitPercent(data);
    };
    connect(limitCombo, &QComboBox::currentIndexChanged, this, applyLimit);
    connect(limitSpin, &QSpinBox::valueChanged, this, [applyLimit, limitCombo](int) {
        if (limitCombo->currentData().toInt() == 0) {
            applyLimit();
        }
    });

    auto *note = new QLabel(I18n::t(
        "LaptopCheck runs locally. Settings are stored on this computer. "
        "The internet is not required for diagnostics."));
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("Muted"));

    root->addLayout(header);
    root->addWidget(languageLabel);
    root->addWidget(languageCombo);
    root->addWidget(deviceLabel);
    root->addWidget(deviceCombo);
    root->addWidget(deviceHint);
    root->addWidget(animations);
    root->addWidget(confirm);
    root->addWidget(pathLabel);
    root->addLayout(pathRow);
    root->addWidget(limitLabel);
    root->addWidget(limitHint);
    root->addLayout(limitRow);
    root->addWidget(note);
    root->addStretch();

    connect(back, &QPushButton::clicked, this, &SettingsPage::backRequested);
    const auto syncLimitVisibility = [this, limitLabel, limitHint, limitCombo, limitSpin]() {
        const bool laptop = m_settings->deviceType() != DeviceType::Desktop;
        limitLabel->setVisible(laptop);
        limitHint->setVisible(laptop);
        limitCombo->setVisible(laptop);
        limitSpin->setVisible(laptop);
    };
    syncLimitVisibility();

    connect(languageCombo, &QComboBox::currentIndexChanged, this, [this, languageCombo](int index) {
        if (index < 0) {
            return;
        }
        const auto language = static_cast<AppLanguage>(languageCombo->itemData(index).toInt());
        m_settings->setLanguage(language);
    });
    connect(deviceCombo, &QComboBox::currentIndexChanged, this, [this, deviceCombo, syncLimitVisibility](int index) {
        if (index < 0) {
            return;
        }
        const auto type = static_cast<DeviceType>(deviceCombo->itemData(index).toInt());
        m_settings->setDeviceType(type);
        syncLimitVisibility();
    });
    connect(animations, &QCheckBox::toggled, m_settings, &AppSettings::setAnimationsEnabled);
    connect(confirm, &QCheckBox::toggled, m_settings, &AppSettings::setConfirmExit);
    connect(pathEdit, &QLineEdit::editingFinished, this, [this, pathEdit]() {
        m_settings->setReportsDirectory(pathEdit->text().trimmed());
    });
    connect(browse, &QPushButton::clicked, this, [this, pathEdit]() {
        const QString dir = QFileDialog::getExistingDirectory(this, I18n::t("Reports folder"), pathEdit->text());
        if (!dir.isEmpty()) {
            pathEdit->setText(dir);
            m_settings->setReportsDirectory(dir);
        }
    });
}

} // namespace lc