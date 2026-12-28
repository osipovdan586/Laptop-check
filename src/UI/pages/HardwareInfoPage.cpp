#include "UI/pages/HardwareInfoPage.h"
#include "BatteryDiagnostics/BatteryHealth.h"
#include "i18n/I18n.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace lc {
namespace {

QWidget *infoCard(const QString &title, const QString &value)
{
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("Card"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    auto *label = new QLabel(title);
    label->setObjectName(QStringLiteral("Muted"));
    auto *text = new QLabel(value.isEmpty() ? I18n::t("Could not determine") : value);
    text->setWordWrap(true);
    text->setStyleSheet(QStringLiteral("font-size:16px; font-weight:600;"));
    layout->addWidget(label);
    layout->addWidget(text);
    return card;
}

} // namespace

HardwareInfoPage::HardwareInfoPage(DiagnosticEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("Back"));
    auto *title = new QLabel(I18n::t("Laptop information"));
    title->setObjectName(QStringLiteral("PageTitle"));
    auto *reload = new QPushButton(I18n::t("Refresh"));
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(title, 1);
    header->addWidget(reload);

    auto *hint = new QLabel(I18n::t(
        "Only information Windows could provide is shown. An empty field means no data, not a hidden spec."));
    hint->setWordWrap(true);
    hint->setObjectName(QStringLiteral("Muted"));

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *container = new QWidget;
    m_content = new QVBoxLayout(container);
    m_content->setSpacing(12);
    scroll->setWidget(container);

    root->addLayout(header);
    root->addWidget(hint);
    root->addWidget(scroll, 1);

    connect(back, &QPushButton::clicked, this, &HardwareInfoPage::backRequested);
    connect(reload, &QPushButton::clicked, this, &HardwareInfoPage::refresh);
}

void HardwareInfoPage::refresh()
{
    if (m_engine->isScanRunning()) {
        refreshFromSession();
        return;
    }
    display({});
    m_engine->refreshHardwareAsync();
}

void HardwareInfoPage::refreshFromSession()
{
    display(m_engine->session().hardware());
}

void HardwareInfoPage::display(const HardwareSnapshot &hardware)
{
    while (QLayoutItem *item = m_content->takeAt(0)) {
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    if (!hardware.collected) {
        m_content->addWidget(infoCard(I18n::t("Status"),
                                      I18n::t("Collection is not finished yet or data is unavailable.")));
        m_content->addStretch();
        return;
    }

    m_content->addWidget(infoCard(I18n::t("Manufacturer"), hardware.manufacturer));
    m_content->addWidget(infoCard(I18n::t("Model"), hardware.model));
    m_content->addWidget(infoCard(I18n::t("Serial number"), hardware.serialNumber));

    QString cpu = hardware.cpuName;
    if (hardware.cpuCores > 0) {
        cpu += I18n::t("\nCores: %1, threads: %2").arg(hardware.cpuCores).arg(hardware.cpuLogicalProcessors);
    }
    if (hardware.cpuBaseMhz) {
        cpu += I18n::t("\nBase frequency: %1 MHz").arg(*hardware.cpuBaseMhz);
    }
    if (hardware.cpuCurrentMhz) {
        cpu += I18n::t("\nCurrent frequency: %1 MHz").arg(*hardware.cpuCurrentMhz);
    }
    if (hardware.cpuMaxMhz && hardware.cpuMaxMhz != hardware.cpuBaseMhz) {
        cpu += I18n::t("\nMax frequency: %1 MHz").arg(*hardware.cpuMaxMhz);
    }
    if (!hardware.cpuStatus.isEmpty()) {
        cpu += I18n::t("\nWindows status: %1").arg(hardware.cpuStatus);
    }
    m_content->addWidget(infoCard(I18n::t("Processor"), cpu));

    QString ram;
    if (hardware.ramBytes > 0) {
        ram = I18n::t("Total: %1").arg(formatBytes(hardware.ramBytes));
        if (hardware.ramAvailableBytes > 0) {
            ram += I18n::t("\nAvailable: %1").arg(formatBytes(hardware.ramAvailableBytes));
        }
        if (hardware.ramUsedBytes > 0) {
            ram += I18n::t("\nIn use: %1").arg(formatBytes(hardware.ramUsedBytes));
        }
        ram += I18n::t("\nModules: %1").arg(hardware.memoryModules.size());
    }
    m_content->addWidget(infoCard(I18n::t("Memory"), ram));

    QString gpu;
    if (!hardware.gpus.isEmpty()) {
        for (const GpuAdapterSnapshot &adapter : hardware.gpus) {
            if (!gpu.isEmpty()) {
                gpu += QLatin1Char('\n');
            }
            gpu += adapter.name;
            if (adapter.fromDxgi) {
                gpu += QStringLiteral(" — %1").arg(formatBytes(adapter.dedicatedVideoMemory));
            }
            if (!adapter.driver.isEmpty()) {
                gpu += I18n::t("\nDriver: %1").arg(adapter.driver);
            }
        }
    } else {
        gpu = hardware.gpuName;
    }
    m_content->addWidget(infoCard(I18n::t("Graphics adapter"), gpu));
    m_content->addWidget(infoCard(I18n::t("System"), hardware.osName));
    m_content->addWidget(infoCard(I18n::t("BIOS"),
                                  QStringLiteral("%1 %2").arg(hardware.biosVendor, hardware.biosVersion).trimmed()));

    QString disks;
    for (const DiskSnapshot &disk : hardware.disks) {
        disks += disk.model;
        if (!disk.mediaKind.isEmpty()) {
            disks += QStringLiteral(" (%1)").arg(disk.mediaKind);
        }
        disks += QStringLiteral(" — %1").arg(formatBytes(disk.sizeBytes));
        if (disk.freeBytes) {
            disks += I18n::t(", free %1").arg(formatBytes(*disk.freeBytes));
        }
        if (!disk.healthText.isEmpty()) {
            disks += QStringLiteral(", %1").arg(disk.healthText);
        }
        disks += QLatin1Char('\n');
    }
    m_content->addWidget(infoCard(I18n::t("Storage"), disks.trimmed()));

    QString battery = formatBatteryCardText(hardware.battery);
    if (hardware.battery.cycleCount) {
        battery += I18n::t("\nCycles: %1.").arg(*hardware.battery.cycleCount);
    }
    m_content->addWidget(infoCard(I18n::t("Battery"), battery.trimmed()));

    for (const QString &note : hardware.notes) {
        auto *noteLabel = new QLabel(note);
        noteLabel->setWordWrap(true);
        noteLabel->setObjectName(QStringLiteral("Muted"));
        m_content->addWidget(noteLabel);
    }
    m_content->addStretch();
}

} // namespace lc