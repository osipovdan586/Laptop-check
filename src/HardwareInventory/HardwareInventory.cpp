#include "HardwareInventory/HardwareInventory.h"
#include "i18n/I18n.h"

namespace lc {
namespace {

QString collapse(QString value)
{
    value = value.toLower().trimmed();
    while (value.contains(QStringLiteral("  "))) {
        value.replace(QStringLiteral("  "), QStringLiteral(" "));
    }
    return value;
}

bool namesMatch(const QString &a, const QString &b)
{
    if (a.isEmpty() || b.isEmpty()) {
        return false;
    }
    const QString left = collapse(a);
    const QString right = collapse(b);
    return left == right || left.contains(right) || right.contains(left);
}

const ComponentRating *ratingFor(const HardwareTierReport &report, ComponentKind kind, const QString &name)
{
    const ComponentRating *fallback = nullptr;
    for (const ComponentRating &rating : report.ratings) {
        if (rating.kind != kind || !rating.ratingApplicable) {
            continue;
        }
        if (name.isEmpty()) {
            return &rating;
        }
        if (namesMatch(rating.model, name) || namesMatch(rating.title, name)) {
            return &rating;
        }
        if (fallback == nullptr) {
            fallback = &rating;
        }
    }
    return name.isEmpty() ? fallback : nullptr;
}

InventoryCard baseCard(DetectedCategory category, const QString &id)
{
    InventoryCard card;
    card.id = id;
    card.category = category;
    card.categoryTitle = HardwareInventory::categoryTitle(category);
    card.groupTitle = HardwareInventory::groupTitle(category);
    card.detected = true;
    return card;
}

void attachRating(InventoryCard &card, const ComponentRating *rating)
{
    if (rating == nullptr || !rating->ratingApplicable) {
        return;
    }
    card.ratingApplicable = true;
    card.tier = rating->tier;
    card.rating = *rating;
    if (card.manufacturer.isEmpty()) {
        card.manufacturer = rating->manufacturer;
    }
}

InventoryCard fromEnumerated(DetectedCategory category, const EnumeratedDevice &device, int index)
{
    InventoryCard card = baseCard(category, HardwareInventory::categoryTitle(category)
                                                + QLatin1Char('.') + QString::number(index));
    card.name = device.name;
    card.model = device.description.isEmpty() || device.description == device.name
        ? device.name
        : device.description;
    card.manufacturer = device.manufacturer;
    if (!device.pnpClass.isEmpty()) {
        card.facts << I18n::t("PnP class: %1").arg(device.pnpClass);
    }
    if (!device.description.isEmpty() && device.description != device.name) {
        card.facts << device.description;
    }
    card.source = device.source;
    return card;
}

} // namespace

QString HardwareInventory::categoryTitle(DetectedCategory category)
{
    switch (category) {
    case DetectedCategory::Cpu:
        return I18n::t("CPU");
    case DetectedCategory::Gpu:
        return I18n::t("GPU");
    case DetectedCategory::Ram:
        return I18n::t("RAM");
    case DetectedCategory::Motherboard:
        return I18n::t("Motherboard");
    case DetectedCategory::Bios:
        return QStringLiteral("BIOS / UEFI");
    case DetectedCategory::Storage:
        return I18n::t("Storage");
    case DetectedCategory::Display:
        return I18n::t("Display");
    case DetectedCategory::Keyboard:
        return I18n::t("Keyboard");
    case DetectedCategory::Touchpad:
        return I18n::t("Touchpad");
    case DetectedCategory::Mouse:
        return I18n::t("Mouse");
    case DetectedCategory::Webcam:
        return I18n::t("Camera");
    case DetectedCategory::Microphone:
        return I18n::t("Microphone");
    case DetectedCategory::AudioOutput:
        return I18n::t("Audio output");
    case DetectedCategory::AudioController:
        return I18n::t("Audio controller");
    case DetectedCategory::Headphone:
        return I18n::t("Headphones / audio output");
    case DetectedCategory::Wifi:
        return I18n::t("Wi-Fi adapter");
    case DetectedCategory::Ethernet:
        return I18n::t("Ethernet adapter");
    case DetectedCategory::Bluetooth:
        return I18n::t("Bluetooth adapter");
    case DetectedCategory::Battery:
        return I18n::t("Battery");
    case DetectedCategory::Cooling:
        return I18n::t("Cooling");
    case DetectedCategory::UsbController:
        return I18n::t("USB Controller");
    case DetectedCategory::UsbDevice:
        return I18n::t("USB device");
    case DetectedCategory::CardReader:
        return I18n::t("Card reader");
    case DetectedCategory::OpticalDrive:
        return I18n::t("Optical drive");
    case DetectedCategory::Fingerprint:
        return I18n::t("Fingerprint scanner");
    case DetectedCategory::Tpm:
        return QStringLiteral("TPM");
    case DetectedCategory::Other:
        return I18n::t("Other device");
    }
    return I18n::t("Component");
}

QString HardwareInventory::groupTitle(DetectedCategory category)
{
    switch (category) {
    case DetectedCategory::Cpu:
    case DetectedCategory::Gpu:
    case DetectedCategory::Ram:
    case DetectedCategory::Motherboard:
    case DetectedCategory::Bios:
    case DetectedCategory::Storage:
        return I18n::t("Main components");
    case DetectedCategory::Display:
    case DetectedCategory::Keyboard:
    case DetectedCategory::Touchpad:
    case DetectedCategory::Mouse:
    case DetectedCategory::Webcam:
        return I18n::t("Screen and input devices");
    case DetectedCategory::Microphone:
    case DetectedCategory::AudioOutput:
    case DetectedCategory::AudioController:
    case DetectedCategory::Headphone:
        return I18n::t("Audio");
    case DetectedCategory::Wifi:
    case DetectedCategory::Ethernet:
    case DetectedCategory::Bluetooth:
        return I18n::t("Network and connectivity");
    case DetectedCategory::Battery:
    case DetectedCategory::Cooling:
        return I18n::t("Power and cooling");
    case DetectedCategory::UsbController:
    case DetectedCategory::UsbDevice:
    case DetectedCategory::CardReader:
    case DetectedCategory::OpticalDrive:
    case DetectedCategory::Fingerprint:
    case DetectedCategory::Tpm:
    case DetectedCategory::Other:
        return I18n::t("Additional components");
    }
    return I18n::t("Other devices");
}

QVector<InventoryCard> HardwareInventory::build(const HardwareSnapshot &hardware,
                                                const HardwareTierReport &report)
{
    QVector<InventoryCard> cards;
    if (!hardware.collected) {
        return cards;
    }

    if (!hardware.cpuName.trimmed().isEmpty() || hardware.cpuCores > 0) {
        InventoryCard card = baseCard(DetectedCategory::Cpu, QStringLiteral("cpu"));
        card.name = hardware.cpuName.isEmpty() ? I18n::t("CPU") : hardware.cpuName;
        card.model = hardware.cpuName;
        if (hardware.cpuCores > 0) {
            card.facts << I18n::t("Cores: %1, threads: %2")
                              .arg(hardware.cpuCores)
                              .arg(hardware.cpuLogicalProcessors);
        }
        if (hardware.cpuBaseMhz) {
            card.facts << I18n::t("Base frequency: %1 MHz").arg(*hardware.cpuBaseMhz);
        }
        if (!hardware.cpuStatus.isEmpty()) {
            card.facts << I18n::t("Windows status: %1").arg(hardware.cpuStatus);
        }
        card.source = I18n::t("Win32_Processor / Registry");
        attachRating(card, ratingFor(report, ComponentKind::Cpu, hardware.cpuName));
        cards << card;
    }

    int gpuIndex = 0;
    for (const GpuAdapterSnapshot &gpu : hardware.gpus) {
        if (gpu.software
            || gpu.name.contains(QStringLiteral("Basic Render"), Qt::CaseInsensitive)) {
            continue;
        }
        InventoryCard card = baseCard(DetectedCategory::Gpu, QStringLiteral("gpu.%1").arg(++gpuIndex));
        card.name = gpu.name;
        card.model = gpu.name;
        card.manufacturer = gpu.vendor;
        if (gpu.fromDxgi && gpu.dedicatedVideoMemory > 0) {
            card.facts << I18n::t("DXGI dedicated memory: %1").arg(formatBytes(gpu.dedicatedVideoMemory));
        }
        if (gpu.sharedSystemMemory > 0) {
            card.facts << I18n::t("Shared memory: %1").arg(formatBytes(gpu.sharedSystemMemory));
        }
        if (!gpu.driver.isEmpty()) {
            card.facts << I18n::t("Driver: %1").arg(gpu.driver);
        }
        if (!gpu.status.isEmpty()) {
            card.facts << I18n::t("Status: %1").arg(gpu.status);
        }
        card.source = gpu.fromDxgi ? QStringLiteral("DXGI + Win32_VideoController")
                                   : QStringLiteral("Win32_VideoController");
        attachRating(card, ratingFor(report, ComponentKind::Gpu, gpu.name));
        cards << card;
    }

    if (hardware.ramBytes > 0 || !hardware.memoryModules.isEmpty()) {
        InventoryCard card = baseCard(DetectedCategory::Ram, QStringLiteral("ram"));
        card.name = I18n::t("RAM");
        QStringList parts;
        if (hardware.ramBytes > 0) {
            parts << formatBytes(hardware.ramBytes);
        }
        if (!hardware.ramType.isEmpty()) {
            parts << hardware.ramType;
        }
        card.model = parts.join(QStringLiteral(" · "));
        card.facts << I18n::t("Total: %1").arg(hardware.ramBytes > 0 ? formatBytes(hardware.ramBytes)
                                                                     : I18n::t("could not determine capacity"));
        card.facts << I18n::t("Modules: %1").arg(hardware.memoryModules.size());
        int moduleIndex = 1;
        for (const MemoryModuleSnapshot &module : hardware.memoryModules) {
            QString line = I18n::t("Module %1: %2").arg(moduleIndex++).arg(formatBytes(module.capacityBytes));
            if (module.speedMHz > 0) {
                line += I18n::t(", %1 MT/s").arg(module.speedMHz);
            }
            if (!module.manufacturer.isEmpty()) {
                line += QStringLiteral(", %1").arg(module.manufacturer);
            }
            if (!module.partNumber.isEmpty()) {
                line += QLatin1Char(' ') + module.partNumber.trimmed();
            }
            card.facts << line;
        }
        card.source = QStringLiteral("GlobalMemoryStatusEx / Win32_PhysicalMemory");
        attachRating(card, ratingFor(report, ComponentKind::Ram, {}));
        cards << card;
    }

    if (!hardware.boardManufacturer.isEmpty() || !hardware.boardProduct.isEmpty()) {
        InventoryCard card = baseCard(DetectedCategory::Motherboard, QStringLiteral("board"));
        card.manufacturer = hardware.boardManufacturer;
        card.model = hardware.boardProduct.isEmpty() ? hardware.boardManufacturer : hardware.boardProduct;
        card.name = card.model;
        if (!hardware.boardSerial.isEmpty()
            && hardware.boardSerial.compare(QStringLiteral("None"), Qt::CaseInsensitive) != 0) {
            card.facts << I18n::t("Board serial number: %1").arg(hardware.boardSerial);
        }
        card.source = QStringLiteral("Win32_BaseBoard");
        cards << card;
    }

    if (!hardware.biosVendor.isEmpty() || !hardware.biosVersion.isEmpty()) {
        InventoryCard card = baseCard(DetectedCategory::Bios, QStringLiteral("bios"));
        card.manufacturer = hardware.biosVendor;
        card.model = hardware.biosVersion.isEmpty() ? hardware.biosVendor : hardware.biosVersion;
        card.name = QStringLiteral("%1 %2").arg(hardware.biosVendor, hardware.biosVersion).trimmed();
        if (!hardware.biosDate.isEmpty()) {
            card.facts << I18n::t("Date: %1").arg(hardware.biosDate);
        }
        card.source = I18n::t("BIOS registry / Win32_BIOS");
        cards << card;
    }

    int diskIndex = 0;
    for (const DiskSnapshot &disk : hardware.disks) {
        InventoryCard card = baseCard(DetectedCategory::Storage, QStringLiteral("disk.%1").arg(++diskIndex));
        card.name = disk.model.isEmpty() ? I18n::t("Storage") : disk.model;
        card.model = card.name;
        if (disk.sizeBytes > 0) {
            card.facts << I18n::t("Volume: %1").arg(formatBytes(disk.sizeBytes));
        }
        if (!disk.mediaKind.isEmpty()) {
            card.facts << I18n::t("Type: %1").arg(disk.mediaKind);
        }
        const QString bus = disk.busType.isEmpty() ? disk.interfaceType : disk.busType;
        if (!bus.isEmpty()) {
            card.facts << I18n::t("Interface: %1").arg(bus);
        }
        card.source = QStringLiteral("Win32_DiskDrive / Storage");
        attachRating(card, ratingFor(report, ComponentKind::Storage, disk.model));
        cards << card;
    }

    int displayIndex = 0;
    for (const DisplaySnapshot &display : hardware.displays) {
        InventoryCard card = baseCard(DetectedCategory::Display, QStringLiteral("display.%1").arg(++displayIndex));
        QString displayName = display.name;
        for (const GpuAdapterSnapshot &gpu : hardware.gpus) {
            if (namesMatch(displayName, gpu.name)) {
                displayName = (displayIndex == 1) ? I18n::t("Built-in display") : I18n::t("Display");
                break;
            }
        }
        card.name = displayName.isEmpty() ? I18n::t("Display") : displayName;
        if (display.width > 0 && display.height > 0) {
            card.model = QStringLiteral("%1 × %2").arg(display.width).arg(display.height);
            if (display.refreshHz > 0) {
                card.model += I18n::t(", %1 Hz").arg(qRound(display.refreshHz));
            }
            card.facts << I18n::t("Resolution: %1 × %2").arg(display.width).arg(display.height);
        } else {
            card.model = card.name;
        }
        if (display.refreshHz > 0) {
            card.facts << I18n::t("Frequency: %1 Hz").arg(qRound(display.refreshHz));
        }
        card.source = QStringLiteral("EnumDisplaySettings / DXGI");
        attachRating(card, ratingFor(report, ComponentKind::Display, card.model));
        cards << card;
    }

    int index = 0;
    for (const EnumeratedDevice &device : hardware.keyboards) {
        cards << fromEnumerated(DetectedCategory::Keyboard, device, ++index);
    }
    index = 0;
    for (const EnumeratedDevice &device : hardware.touchpads) {
        cards << fromEnumerated(DetectedCategory::Touchpad, device, ++index);
    }
    index = 0;
    for (const EnumeratedDevice &device : hardware.mice) {
        cards << fromEnumerated(DetectedCategory::Mouse, device, ++index);
    }
    index = 0;
    for (const EnumeratedDevice &device : hardware.cameras) {
        cards << fromEnumerated(DetectedCategory::Webcam, device, ++index);
    }

    for (const AudioEndpointSnapshot &endpoint : hardware.audioEndpoints) {
        DetectedCategory category = DetectedCategory::AudioOutput;
        if (endpoint.capture) {
            category = DetectedCategory::Microphone;
        } else if (endpoint.formFactor == QStringLiteral("Headphones")
                   || endpoint.formFactor == QStringLiteral("Headset")) {
            category = DetectedCategory::Headphone;
        }
        InventoryCard card = baseCard(category, categoryTitle(category) + QLatin1Char('.') + endpoint.name);
        card.name = endpoint.name;
        card.model = endpoint.name;
        if (!endpoint.formFactor.isEmpty()) {
            card.facts << I18n::t("Form factor: %1").arg(endpoint.formFactor);
        }
        card.facts << (endpoint.capture ? I18n::t("Record") : I18n::t("Play"));
        card.source = endpoint.source;
        cards << card;
    }

    index = 0;
    for (const AudioDeviceSnapshot &device : hardware.audioDevices) {
        const QString audioName = collapse(device.name);
        if (audioName.contains(QStringLiteral("virtual"))
            || audioName.contains(QStringLiteral("broadcast"))
            || audioName.contains(QStringLiteral("mirroring"))
            || audioName.contains(QStringLiteral("easy surround"))
            || audioName.contains(QStringLiteral("служб потоков"))
            || audioName.contains(QStringLiteral("stream services"))) {
            continue;
        }
        InventoryCard card = baseCard(DetectedCategory::AudioController,
                                      QStringLiteral("audioctl.%1").arg(++index));
        card.name = device.name;
        card.model = device.name;
        if (!device.status.isEmpty()) {
            card.facts << I18n::t("Status: %1").arg(device.status);
        }
        card.source = QStringLiteral("Win32_SoundDevice / PnP MEDIA");
        cards << card;
    }

    index = 0;
    for (const NetworkAdapterSnapshot &adapter : hardware.networks) {
        DetectedCategory category = DetectedCategory::Other;
        if (adapter.adapterKind == QStringLiteral("Wi-Fi")) {
            category = DetectedCategory::Wifi;
        } else if (adapter.adapterKind == QStringLiteral("Ethernet")) {
            category = DetectedCategory::Ethernet;
        } else {
            continue;
        }
        InventoryCard card = baseCard(category, QStringLiteral("net.%1").arg(++index));
        card.name = adapter.name;
        card.model = adapter.name;
        if (!adapter.netConnectionId.isEmpty()) {
            card.facts << I18n::t("Connection: %1").arg(adapter.netConnectionId);
        }
        if (!adapter.connectionText.isEmpty()) {
            card.facts << adapter.connectionText;
        }
        if (!adapter.mac.isEmpty()) {
            card.facts << QStringLiteral("MAC: %1").arg(adapter.mac);
        }
        card.source = QStringLiteral("Win32_NetworkAdapter");
        cards << card;
    }

    index = 0;
    for (const EnumeratedDevice &device : hardware.bluetoothAdapters) {
        cards << fromEnumerated(DetectedCategory::Bluetooth, device, ++index);
    }

    if (hardware.battery.present || hardware.battery.designCapacityMWh
        || hardware.battery.chargePercent) {
        InventoryCard card = baseCard(DetectedCategory::Battery, QStringLiteral("battery"));
        card.name = hardware.battery.name.isEmpty() ? I18n::t("Battery") : hardware.battery.name;
        card.model = card.name;
        if (hardware.battery.chargePercent) {
            card.facts << I18n::t("Current charge: %1%").arg(*hardware.battery.chargePercent);
        }
        if (hardware.battery.chargeLimitPercent) {
            card.facts << I18n::t("Charging limit: %1% (%2)")
                              .arg(*hardware.battery.chargeLimitPercent)
                              .arg(chargeLimitTrustLabel(hardware.battery.chargeLimitTrust));
        } else {
            card.facts << I18n::t("Charging limit: Not defined");
        }
        if (hardware.battery.designCapacityMWh) {
            card.facts << I18n::t("Design capacity: %1 MWh").arg(*hardware.battery.designCapacityMWh);
        }
        if (hardware.battery.fullChargeCapacityMWh) {
            card.facts << I18n::t("Full charge capacity: %1 mW·h").arg(*hardware.battery.fullChargeCapacityMWh);
        }
        if (hardware.battery.wearPercent) {
            card.facts << I18n::t("Estimated wear: %1%")
                              .arg(*hardware.battery.wearPercent, 0, 'f', 1);
        }
        card.facts << I18n::t("Battery status: %1")
                          .arg(batteryHealthCode(hardware.battery.healthStatus));
        card.facts << I18n::t(
            "A maximum charge limit extends battery lifespan. It does not mean the battery is worn out.");
        if (!hardware.battery.chemistry.isEmpty()) {
            card.facts << I18n::t("Chemistry: %1").arg(hardware.battery.chemistry);
        }
        card.source = hardware.battery.capacitySource.isEmpty()
            ? QStringLiteral("Windows Battery API / WMI")
            : hardware.battery.capacitySource;
        cards << card;
    }

    index = 0;
    for (const EnumeratedDevice &device : hardware.coolingDevices) {
        InventoryCard card = fromEnumerated(DetectedCategory::Cooling, device, ++index);
        if (!device.description.isEmpty()) {
            card.facts << device.description;
        }
        cards << card;
    }

    index = 0;
    for (const EnumeratedDevice &device : hardware.usbControllers) {
        cards << fromEnumerated(DetectedCategory::UsbController, device, ++index);
    }
    index = 0;
    for (const EnumeratedDevice &device : hardware.usbDevices) {
        bool duplicate = false;
        for (const InventoryCard &card : cards) {
            if (namesMatch(card.name, device.name)) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            continue;
        }
        cards << fromEnumerated(DetectedCategory::UsbDevice, device, ++index);
    }
    index = 0;
    for (const EnumeratedDevice &device : hardware.cardReaders) {
        cards << fromEnumerated(DetectedCategory::CardReader, device, ++index);
    }
    index = 0;
    for (const EnumeratedDevice &device : hardware.opticalDrives) {
        cards << fromEnumerated(DetectedCategory::OpticalDrive, device, ++index);
    }
    index = 0;
    for (const EnumeratedDevice &device : hardware.fingerprintReaders) {
        cards << fromEnumerated(DetectedCategory::Fingerprint, device, ++index);
    }

    if (hardware.tpm.present) {
        InventoryCard card = baseCard(DetectedCategory::Tpm, QStringLiteral("tpm"));
        card.name = QStringLiteral("TPM");
        card.model = hardware.tpm.specVersion.isEmpty()
            ? I18n::t("Security module detected")
            : QStringLiteral("TPM %1").arg(hardware.tpm.specVersion);
        card.manufacturer = hardware.tpm.manufacturer;
        if (hardware.tpm.enabled) {
            card.facts << (*hardware.tpm.enabled ? I18n::t("Enabled") : I18n::t("Disabled"));
        }
        if (hardware.tpm.activated) {
            card.facts << (*hardware.tpm.activated ? I18n::t("Activated") : I18n::t("Not activated"));
        }
        if (!hardware.tpm.specVersion.isEmpty()) {
            card.facts << I18n::t("Specification: %1").arg(hardware.tpm.specVersion);
        }
        card.source = hardware.tpm.source;
        cards << card;
    }

    index = 0;
    for (const EnumeratedDevice &device : hardware.otherDevices) {
        cards << fromEnumerated(DetectedCategory::Other, device, ++index);
    }

    return cards;
}

} // namespace lc
