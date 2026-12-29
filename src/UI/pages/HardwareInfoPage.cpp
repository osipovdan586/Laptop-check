#include "UI/pages/HardwareInfoPage.h"

#include "BatteryDiagnostics/BatteryHealth.h"
#include "UI/Theme.h"
#include "UI/UiIcons.h"
#include "UI/widgets/MetricTile.h"
#include "UI/widgets/PageHeader.h"
#include "UI/widgets/StatusBadge.h"
#include "UI/widgets/UiCard.h"
#include "i18n/I18n.h"

#include <QApplication>
#include <QClipboard>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace lc {
namespace {

QString dash(const QString &value)
{
    return value.trimmed().isEmpty() ? QStringLiteral("—") : value;
}

QString mhzText(const std::optional<quint32> &mhz)
{
    return mhz ? QStringLiteral("%1 MHz").arg(*mhz) : QStringLiteral("—");
}

QWidget *kvRow(const QString &key, const QString &value)
{
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 4, 0, 4);
    layout->setSpacing(12);
    auto *k = new QLabel(key);
    k->setObjectName(QStringLiteral("Muted"));
    auto *v = new QLabel(dash(value));
    v->setWordWrap(true);
    v->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(k);
    layout->addWidget(v, 1);
    return row;
}

void clearLayout(QLayout *layout)
{
    while (layout != nullptr && layout->count() > 0) {
        QLayoutItem *item = layout->takeAt(0);
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        } else if (item->layout() != nullptr) {
            clearLayout(item->layout());
            delete item->layout();
        }
        delete item;
    }
}

} // namespace

HardwareInfoPage::HardwareInfoPage(DiagnosticEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    auto *header = new PageHeader;
    header->setTitle(I18n::t("Laptop information"));
    header->setSubtitle(I18n::t(
        "Only data Windows could provide. An empty field means no data, not a hidden spec."));
    m_updated = new QLabel;
    m_updated->setObjectName(QStringLiteral("Muted"));
    Theme::applyTabularNums(m_updated);
    auto *reload = new QPushButton(I18n::t("Refresh"));
    reload->setIcon(UiIcons::icon(QStringLiteral("refresh"), QColor(QStringLiteral("#F3F4F6")), 14));
    header->addTrailing(m_updated);
    header->addTrailing(reload);

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *container = new QWidget;
    m_grid = new QGridLayout(container);
    m_grid->setContentsMargins(0, 0, 0, 8);
    m_grid->setHorizontalSpacing(16);
    m_grid->setVerticalSpacing(16);
    m_grid->setColumnStretch(0, 1);
    m_grid->setColumnStretch(1, 1);
    scroll->setWidget(container);

    root->addWidget(header);
    root->addWidget(scroll, 1);

    connect(header, &PageHeader::backRequested, this, &HardwareInfoPage::backRequested);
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
    clearLayout(m_grid);

    if (hardware.collected && hardware.collectedAt.isValid()) {
        m_updated->setText(I18n::t("Updated %1", hardware.collectedAt.toLocalTime().toString(QStringLiteral("HH:mm"))));
        m_updated->setVisible(true);
    } else {
        m_updated->clear();
        m_updated->setVisible(false);
    }

    auto *device = new UiCard;
    device->setHeader(I18n::t("Device"));
    auto *model = new QLabel(dash(hardware.model));
    model->setStyleSheet(QStringLiteral("font-size:22px; font-weight:700;"));
    model->setWordWrap(true);
    auto *maker = new QLabel(dash(hardware.manufacturer));
    maker->setObjectName(QStringLiteral("Muted"));
    maker->setWordWrap(true);
    device->body()->addWidget(model);
    device->body()->addWidget(maker);
    device->body()->addWidget(kvRow(I18n::t("Manufacturer"), hardware.manufacturer));
    device->body()->addWidget(kvRow(I18n::t("Model"), hardware.model));

    auto *serialRow = new QWidget;
    auto *serialLayout = new QHBoxLayout(serialRow);
    serialLayout->setContentsMargins(0, 4, 0, 0);
    serialLayout->setSpacing(8);
    auto *serialKey = new QLabel(I18n::t("Serial number"));
    serialKey->setObjectName(QStringLiteral("Muted"));
    auto *serial = new QLabel(dash(hardware.serialNumber));
    serial->setObjectName(QStringLiteral("Serial"));
    Theme::applyTabularNums(serial);
    auto *copy = new QPushButton;
    copy->setObjectName(QStringLiteral("IconBtn"));
    copy->setIcon(UiIcons::icon(QStringLiteral("copy"), QColor(QStringLiteral("#9CA3AF")), 14));
    copy->setFixedSize(34, 34);
    copy->setEnabled(!hardware.serialNumber.trimmed().isEmpty());
    copy->setToolTip(I18n::t("Copy"));
    serialLayout->addWidget(serialKey);
    serialLayout->addStretch();
    serialLayout->addWidget(serial, 1);
    serialLayout->addWidget(copy);
    device->body()->addWidget(serialRow);
    connect(copy, &QPushButton::clicked, this, [serialText = hardware.serialNumber]() {
        if (QClipboard *clipboard = QApplication::clipboard()) {
            clipboard->setText(serialText);
        }
    });

    auto *cpu = new UiCard;
    auto *cpuBadge = new StatusBadge;
    if (!hardware.cpuStatus.trimmed().isEmpty()) {
        const QString status = hardware.cpuStatus.trimmed();
        if (status.compare(QStringLiteral("OK"), Qt::CaseInsensitive) == 0) {
            cpuBadge->setOkText(I18n::t("Windows status: OK"));
        } else {
            cpuBadge->setOkText(I18n::t("Windows status: %1", status));
        }
    } else {
        cpuBadge->setVisible(false);
    }
    cpu->setHeader(I18n::t("Processor"), {}, cpuBadge);
    auto *cpuName = new QLabel(dash(hardware.cpuName));
    cpuName->setStyleSheet(QStringLiteral("font-size:20px; font-weight:700;"));
    cpuName->setWordWrap(true);
    cpu->body()->addWidget(cpuName);
    auto *cpuGrid = new QGridLayout;
    cpuGrid->setHorizontalSpacing(8);
    cpuGrid->setVerticalSpacing(8);
    cpuGrid->addWidget(new MetricTile(I18n::t("Cores"),
                                      hardware.cpuCores > 0 ? QString::number(hardware.cpuCores) : QString()),
                       0, 0);
    cpuGrid->addWidget(new MetricTile(I18n::t("Threads"),
                                      hardware.cpuLogicalProcessors > 0
                                          ? QString::number(hardware.cpuLogicalProcessors)
                                          : QString()),
                       0, 1);
    cpuGrid->addWidget(new MetricTile(I18n::t("Base frequency"), mhzText(hardware.cpuBaseMhz)), 1, 0);
    cpuGrid->addWidget(new MetricTile(I18n::t("Current frequency"), mhzText(hardware.cpuCurrentMhz)), 1, 1);
    cpuGrid->setColumnStretch(0, 1);
    cpuGrid->setColumnStretch(1, 1);
    cpu->body()->addLayout(cpuGrid);

    auto *memory = new UiCard;
    auto *modules = new QLabel(I18n::t("%1 modules").arg(hardware.memoryModules.size()));
    modules->setObjectName(QStringLiteral("Muted"));
    Theme::applyTabularNums(modules);
    memory->setHeader(I18n::t("Memory"), {}, modules);
    auto *total = new QLabel(hardware.ramBytes > 0
                                 ? I18n::t("%1 total installed", formatBytes(hardware.ramBytes))
                                 : QStringLiteral("—"));
    total->setStyleSheet(QStringLiteral("font-size:22px; font-weight:700;"));
    Theme::applyTabularNums(total);
    memory->body()->addWidget(total);

    auto *bar = new QProgressBar;
    bar->setObjectName(QStringLiteral("Thin"));
    bar->setTextVisible(false);
    bar->setRange(0, 100);
    int percent = 0;
    if (hardware.ramBytes > 0 && hardware.ramUsedBytes > 0) {
        percent = static_cast<int>((hardware.ramUsedBytes * 100) / hardware.ramBytes);
    }
    bar->setValue(percent);
    memory->body()->addWidget(bar);

    auto *usageRow = new QHBoxLayout;
    auto *inUse = new QLabel(hardware.ramUsedBytes > 0
                                 ? I18n::t("In use %1").arg(formatBytes(hardware.ramUsedBytes))
                                 : I18n::t("In use —"));
    inUse->setObjectName(QStringLiteral("Dim"));
    auto *available = new QLabel(hardware.ramAvailableBytes > 0
                                     ? I18n::t("Available %1").arg(formatBytes(hardware.ramAvailableBytes))
                                     : I18n::t("Available —"));
    available->setObjectName(QStringLiteral("Dim"));
    auto *pct = new QLabel(hardware.ramBytes > 0 ? QStringLiteral("%1%").arg(percent) : QStringLiteral("—"));
    pct->setObjectName(QStringLiteral("Muted"));
    Theme::applyTabularNums(inUse);
    Theme::applyTabularNums(available);
    Theme::applyTabularNums(pct);
    usageRow->addWidget(inUse);
    usageRow->addStretch();
    usageRow->addWidget(available);
    usageRow->addStretch();
    usageRow->addWidget(pct);
    memory->body()->addLayout(usageRow);

    auto *memGrid = new QGridLayout;
    memGrid->setHorizontalSpacing(8);
    memGrid->setVerticalSpacing(8);
    memGrid->addWidget(new MetricTile(I18n::t("Total"),
                                      hardware.ramBytes > 0 ? formatBytes(hardware.ramBytes) : QString()),
                       0, 0);
    memGrid->addWidget(new MetricTile(I18n::t("In use"),
                                      hardware.ramUsedBytes > 0 ? formatBytes(hardware.ramUsedBytes) : QString()),
                       0, 1);
    memGrid->addWidget(new MetricTile(I18n::t("Available"),
                                      hardware.ramAvailableBytes > 0 ? formatBytes(hardware.ramAvailableBytes)
                                                                     : QString()),
                       0, 2);
    memGrid->addWidget(new MetricTile(I18n::t("Modules"), QString::number(hardware.memoryModules.size())), 0, 3);
    for (int i = 0; i < 4; ++i) {
        memGrid->setColumnStretch(i, 1);
    }
    memory->body()->addLayout(memGrid);

    auto *rest = new UiCard;
    rest->setHeader(I18n::t("Storage, battery, display"));
    const bool hasExtras = hardware.collected
        && (!hardware.disks.isEmpty() || hardware.battery.present || !hardware.displays.isEmpty());
    if (!hasExtras) {
        auto *emptyTitle = new QLabel(I18n::t("Not read yet"));
        emptyTitle->setStyleSheet(QStringLiteral("font-size:16px; font-weight:650;"));
        auto *emptyHint = new QLabel(I18n::t(
            "These fields fill in during a full scan. Empty means Windows gave no data."));
        emptyHint->setObjectName(QStringLiteral("Muted"));
        emptyHint->setWordWrap(true);
        auto *run = new QPushButton(I18n::t("Run scan"));
        run->setObjectName(QStringLiteral("Ghost"));
        run->setIcon(UiIcons::icon(QStringLiteral("play"), QColor(QStringLiteral("#3B82F6")), 12));
        run->setCursor(Qt::PointingHandCursor);
        auto *runRow = new QHBoxLayout;
        runRow->addWidget(run);
        runRow->addStretch();
        rest->body()->addStretch();
        rest->body()->addWidget(emptyTitle);
        rest->body()->addWidget(emptyHint);
        rest->body()->addLayout(runRow);
        rest->body()->addStretch();
        connect(run, &QPushButton::clicked, this, &HardwareInfoPage::runScanRequested);
    } else {
        if (!hardware.disks.isEmpty()) {
            for (const DiskSnapshot &disk : hardware.disks) {
                QString line = disk.model;
                if (!disk.mediaKind.isEmpty()) {
                    line += QStringLiteral(" (%1)").arg(disk.mediaKind);
                }
                if (disk.sizeBytes > 0) {
                    line += QStringLiteral(" — %1").arg(formatBytes(disk.sizeBytes));
                }
                rest->body()->addWidget(kvRow(I18n::t("Storage"), line));
            }
        }
        if (hardware.battery.present) {
            rest->body()->addWidget(kvRow(I18n::t("Battery"), formatBatteryCardText(hardware.battery)));
        }
        if (!hardware.displays.isEmpty()) {
            for (const DisplaySnapshot &display : hardware.displays) {
                QString line = display.name;
                if (display.width > 0 && display.height > 0) {
                    line += QStringLiteral(" %1×%2").arg(display.width).arg(display.height);
                }
                if (display.refreshHz > 0) {
                    line += QStringLiteral(" %1 Hz").arg(display.refreshHz, 0, 'f', 0);
                }
                rest->body()->addWidget(kvRow(I18n::t("Display"), line.trimmed()));
            }
        }
        if (!hardware.gpus.isEmpty() || !hardware.gpuName.isEmpty()) {
            QString gpu = hardware.gpuName;
            if (!hardware.gpus.isEmpty()) {
                gpu = hardware.gpus.first().name;
            }
            rest->body()->addWidget(kvRow(I18n::t("Graphics adapter"), gpu));
        }
        if (!hardware.osName.isEmpty()) {
            rest->body()->addWidget(kvRow(I18n::t("System"), hardware.osName));
        }
        const QString bios = QStringLiteral("%1 %2").arg(hardware.biosVendor, hardware.biosVersion).trimmed();
        if (!bios.isEmpty()) {
            rest->body()->addWidget(kvRow(I18n::t("BIOS"), bios));
        }
        for (const QString &note : hardware.notes) {
            auto *noteLabel = new QLabel(note);
            noteLabel->setWordWrap(true);
            noteLabel->setObjectName(QStringLiteral("Muted"));
            rest->body()->addWidget(noteLabel);
        }
    }

    device->setMinimumHeight(250);
    cpu->setMinimumHeight(250);
    memory->setMinimumHeight(250);
    rest->setMinimumHeight(250);
    m_grid->addWidget(device, 0, 0);
    m_grid->addWidget(cpu, 0, 1);
    m_grid->addWidget(memory, 1, 0);
    m_grid->addWidget(rest, 1, 1);
}

} // namespace lc
