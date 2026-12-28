#include "HardwareInventory/HardwareInventory.h"
#include "HardwareTier/HardwareTier.h"

#include <QCoreApplication>
#include <iostream>

using namespace lc;

namespace {

int g_failed = 0;
int g_passed = 0;

void expect(bool ok, const char *name, const QString &detail = {})
{
    if (ok) {
        ++g_passed;
        std::cout << "PASS  " << name << "\n";
        return;
    }
    ++g_failed;
    std::cout << "FAIL  " << name;
    if (!detail.isEmpty()) {
        std::cout << " — " << detail.toStdString();
    }
    std::cout << "\n";
}

int countCategory(const QVector<InventoryCard> &cards, DetectedCategory category)
{
    int count = 0;
    for (const InventoryCard &card : cards) {
        if (card.category == category) {
            ++count;
        }
    }
    return count;
}

bool hasCategory(const QVector<InventoryCard> &cards, DetectedCategory category)
{
    return countCategory(cards, category) > 0;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LaptopCheckInventoryTests"));

    HardwareSnapshot empty;
    empty.collected = true;
    const QVector<InventoryCard> none = HardwareInventory::build(empty);
    expect(none.isEmpty(), "empty_snapshot_has_no_cards");
    expect(!hasCategory(none, DetectedCategory::Webcam), "missing_webcam_not_invented");
    expect(!hasCategory(none, DetectedCategory::Bluetooth), "missing_bluetooth_not_invented");
    expect(!hasCategory(none, DetectedCategory::CardReader), "missing_card_reader_not_invented");
    expect(!hasCategory(none, DetectedCategory::OpticalDrive), "missing_optical_not_invented");

    HardwareSnapshot machine;
    machine.collected = true;
    machine.cpuName = QStringLiteral("Intel Core i7-14700HX");
    machine.cpuCores = 20;
    machine.cpuLogicalProcessors = 28;
    machine.boardManufacturer = QStringLiteral("Micro-Star International Co., Ltd.");
    machine.boardProduct = QStringLiteral("MS-154L");
    machine.biosVendor = QStringLiteral("American Megatrends International, LLC.");
    machine.biosVersion = QStringLiteral("E154LIMS.109");
    machine.biosDate = QStringLiteral("11/12/2024");
    machine.ramBytes = 32ull * 1024 * 1024 * 1024;
    machine.ramType = QStringLiteral("DDR5");
    MemoryModuleSnapshot dimm1;
    dimm1.manufacturer = QStringLiteral("Samsung");
    dimm1.capacityBytes = 16ull * 1024 * 1024 * 1024;
    dimm1.speedMHz = 5600;
    MemoryModuleSnapshot dimm2 = dimm1;
    machine.memoryModules << dimm1 << dimm2;

    GpuAdapterSnapshot rtx;
    rtx.name = QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU");
    rtx.vendor = QStringLiteral("NVIDIA");
    rtx.fromDxgi = true;
    rtx.dedicatedVideoMemory = 8334082048ull;
    GpuAdapterSnapshot igpu;
    igpu.name = QStringLiteral("Intel(R) UHD Graphics");
    igpu.vendor = QStringLiteral("Intel");
    igpu.fromDxgi = true;
    machine.gpus << rtx << igpu;

    DiskSnapshot nvme;
    nvme.model = QStringLiteral("WD PC SN560");
    nvme.mediaKind = QStringLiteral("SSD");
    nvme.busType = QStringLiteral("NVMe");
    nvme.sizeBytes = 1000204886016ull;
    DiskSnapshot extra;
    extra.model = QStringLiteral("Samsung SSD 990");
    extra.mediaKind = QStringLiteral("SSD");
    extra.busType = QStringLiteral("NVMe");
    extra.sizeBytes = 2000398934016ull;
    machine.disks << nvme << extra;

    DisplaySnapshot display;
    display.name = QStringLiteral("Built-in");
    display.width = 2560;
    display.height = 1600;
    display.refreshHz = 240;
    machine.displays << display;

    NetworkAdapterSnapshot wifi;
    wifi.name = QStringLiteral("Intel Wi-Fi 7 BE200");
    wifi.adapterKind = QStringLiteral("Wi-Fi");
    NetworkAdapterSnapshot ethernet;
    ethernet.name = QStringLiteral("Realtek PCIe GbE Family Controller");
    ethernet.adapterKind = QStringLiteral("Ethernet");
    machine.networks << wifi << ethernet;

    EnumeratedDevice keyboard;
    keyboard.name = QStringLiteral("Standard PS/2 Keyboard");
    keyboard.source = QStringLiteral("test");
    machine.keyboards << keyboard;
    EnumeratedDevice touchpad;
    touchpad.name = QStringLiteral("ELAN Precision Touchpad");
    machine.touchpads << touchpad;
    EnumeratedDevice camera;
    camera.name = QStringLiteral("HD User Facing");
    machine.cameras << camera;
    EnumeratedDevice bt;
    bt.name = QStringLiteral("Intel Bluetooth");
    machine.bluetoothAdapters << bt;

    AudioEndpointSnapshot speakers;
    speakers.name = QStringLiteral("Speakers (Realtek)");
    speakers.formFactor = QStringLiteral("Speakers");
    speakers.capture = false;
    AudioEndpointSnapshot mic;
    mic.name = QStringLiteral("Microphone Array");
    mic.capture = true;
    machine.audioEndpoints << speakers << mic;
    AudioDeviceSnapshot controller;
    controller.name = QStringLiteral("Realtek High Definition Audio");
    machine.audioDevices << controller;

    machine.battery.present = true;
    machine.battery.name = QStringLiteral("Primary");
    machine.battery.designCapacityMWh = 88236;
    machine.tpm.present = true;
    machine.tpm.specVersion = QStringLiteral("2.0");
    machine.tpm.source = QStringLiteral("Win32_Tpm");

    HardwareTierCatalog catalog;
    catalog.loadFromJson(QByteArray(
        "{\"asOf\":\"2026-12-26\",\"source\":\"test\",\"staleAfterDays\":180,"
        "\"aliases\":{\"cpu:i7 14700hx\":\"S\",\"gpu:rtx 4070\":\"A\"}}"));
    const HardwareTierReport report = HardwareTierAnalyzer(catalog).analyze(machine);
    const QVector<InventoryCard> cards = HardwareInventory::build(machine, report);

    expect(hasCategory(cards, DetectedCategory::Cpu), "cpu_detected");
    expect(countCategory(cards, DetectedCategory::Gpu) == 2, "both_gpus_listed");
    expect(countCategory(cards, DetectedCategory::Storage) == 2, "both_disks_listed");
    expect(hasCategory(cards, DetectedCategory::Motherboard), "motherboard_detected");
    expect(hasCategory(cards, DetectedCategory::Bios), "bios_detected");
    expect(hasCategory(cards, DetectedCategory::Display), "display_detected");
    expect(hasCategory(cards, DetectedCategory::Keyboard), "keyboard_detected");
    expect(hasCategory(cards, DetectedCategory::Touchpad), "touchpad_detected");
    expect(hasCategory(cards, DetectedCategory::Webcam), "webcam_detected");
    expect(hasCategory(cards, DetectedCategory::Wifi), "wifi_detected");
    expect(hasCategory(cards, DetectedCategory::Ethernet), "ethernet_detected");
    expect(hasCategory(cards, DetectedCategory::Bluetooth), "bluetooth_detected");
    expect(hasCategory(cards, DetectedCategory::Microphone), "microphone_detected");
    expect(hasCategory(cards, DetectedCategory::AudioOutput), "speakers_detected");
    expect(hasCategory(cards, DetectedCategory::AudioController), "audio_controller_detected");
    expect(hasCategory(cards, DetectedCategory::Battery), "battery_detected");
    expect(hasCategory(cards, DetectedCategory::Tpm), "tpm_detected");
    expect(!hasCategory(cards, DetectedCategory::CardReader), "absent_card_reader_omitted");
    expect(!hasCategory(cards, DetectedCategory::OpticalDrive), "absent_optical_omitted");
    expect(!hasCategory(cards, DetectedCategory::Mouse), "absent_mouse_omitted");
    expect(!hasCategory(cards, DetectedCategory::Fingerprint), "absent_fingerprint_omitted");

    bool keyboardHasTier = false;
    bool cpuHasTier = false;
    bool webcamHasTier = false;
    QStringList names;
    for (const InventoryCard &card : cards) {
        names << card.name;
        if (card.category == DetectedCategory::Keyboard && card.ratingApplicable) {
            keyboardHasTier = true;
        }
        if (card.category == DetectedCategory::Cpu && card.ratingApplicable && card.tier == MarketTier::S) {
            cpuHasTier = true;
        }
        if (card.category == DetectedCategory::Webcam && card.ratingApplicable) {
            webcamHasTier = true;
        }
    }
    expect(cpuHasTier, "cpu_has_market_tier");
    expect(!keyboardHasTier, "keyboard_has_no_game_tier");
    expect(!webcamHasTier, "webcam_has_no_game_tier");

    names.sort();
    bool duplicate = false;
    for (int i = 1; i < names.size(); ++i) {
        if (names[i] == names[i - 1]) {
            duplicate = true;
        }
    }
    expect(!duplicate, "no_duplicate_device_names");

    HardwareSnapshot gpuNamedDisplay = machine;
    gpuNamedDisplay.displays[0].name = QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU");
    const QVector<InventoryCard> renamed = HardwareInventory::build(gpuNamedDisplay, report);
    QStringList renamedNames;
    int displayCards = 0;
    for (const InventoryCard &card : renamed) {
        renamedNames << card.name;
        if (card.category == DetectedCategory::Display) {
            ++displayCards;
            expect(card.name != QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU"),
                   "display_not_named_as_gpu");
        }
    }
    expect(displayCards == 1, "gpu_named_display_still_listed");
    renamedNames.sort();
    bool renamedDup = false;
    for (int i = 1; i < renamedNames.size(); ++i) {
        if (renamedNames[i] == renamedNames[i - 1]) {
            renamedDup = true;
        }
    }
    expect(!renamedDup, "gpu_named_display_not_duplicate");

    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
