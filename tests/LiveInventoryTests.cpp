#include "HardwareInfo/HardwareInfo.h"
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

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LaptopCheckLiveInventoryTests"));

    const HardwareSnapshot hardware = HardwareInfo().collectSystem();
    expect(hardware.collected, "hardware_collected");

    HardwareTierCatalog catalog;
    catalog.loadBundled();
    const HardwareTierReport report = HardwareTierAnalyzer(catalog).analyze(hardware);
    const QVector<InventoryCard> cards = HardwareInventory::build(hardware, report);

    expect(!cards.isEmpty(), "detected_cards_not_empty");

    int gpuHardware = 0;
    for (const GpuAdapterSnapshot &gpu : hardware.gpus) {
        if (!gpu.software && !gpu.name.contains(QStringLiteral("Basic Render"), Qt::CaseInsensitive)) {
            ++gpuHardware;
        }
    }
    expect(countCategory(cards, DetectedCategory::Gpu) == gpuHardware, "gpu_cards_match_detected_gpus",
           QStringLiteral("gpus=%1 cards=%2").arg(gpuHardware).arg(countCategory(cards, DetectedCategory::Gpu)));
    expect(countCategory(cards, DetectedCategory::Storage) == hardware.disks.size(), "storage_cards_match_disks");
    expect(countCategory(cards, DetectedCategory::Webcam) == hardware.cameras.size(), "webcam_only_if_detected");
    expect(countCategory(cards, DetectedCategory::Bluetooth) == hardware.bluetoothAdapters.size(),
           "bluetooth_only_if_detected");
    expect(countCategory(cards, DetectedCategory::CardReader) == hardware.cardReaders.size(),
           "card_reader_only_if_detected");
    expect(countCategory(cards, DetectedCategory::OpticalDrive) == hardware.opticalDrives.size(),
           "optical_only_if_detected");
    expect(countCategory(cards, DetectedCategory::Fingerprint) == hardware.fingerprintReaders.size(),
           "fingerprint_only_if_detected");
    const bool batteryPresent = hardware.battery.present
        || hardware.battery.designCapacityMWh.has_value()
        || hardware.battery.chargePercent.has_value();
    expect((countCategory(cards, DetectedCategory::Battery) > 0) == batteryPresent,
           "battery_card_matches_presence");

    bool emptyName = false;
    bool inventedTier = false;
    QStringList names;
    std::cout << "\nLive inventory (" << cards.size() << " cards)\n";
    for (const InventoryCard &card : cards) {
        std::cout << "  [" << card.groupTitle.toStdString() << "] " << card.categoryTitle.toStdString()
                  << ": " << card.name.toStdString();
        if (card.ratingApplicable) {
            std::cout << "  tier=" << marketTierLabel(card.tier).toStdString();
        }
        std::cout << "\n";
        names << card.name;
        if (card.name.trimmed().isEmpty()) {
            emptyName = true;
        }
        if (!card.ratingApplicable && card.tier != MarketTier::Unrated) {
            inventedTier = true;
        }
        if ((card.category == DetectedCategory::Keyboard || card.category == DetectedCategory::Webcam)
            && card.ratingApplicable) {
            inventedTier = true;
        }
    }
    names.sort();
    bool duplicate = false;
    for (int i = 1; i < names.size(); ++i) {
        if (names[i] == names[i - 1]) {
            duplicate = true;
            std::cout << "DUPLICATE  " << names[i].toStdString() << "\n";
        }
    }
    expect(!emptyName, "no_empty_device_names");
    expect(!duplicate, "no_duplicate_live_names");
    expect(!inventedTier, "no_invented_tiers");
    expect(gpuHardware >= 1, "at_least_one_gpu");

    expect(!hardware.cpuName.trimmed().isEmpty(), "live_cpu_name_detected");
    if (hardware.cpuName.contains(QStringLiteral("14700HX"), Qt::CaseInsensitive)) {
        expect(HardwareTierAnalyzer::cpuIdentityKey(hardware.cpuName) == QStringLiteral("i7 14700hx"),
               "live_14700hx_identity");
        const auto *cpuRating = static_cast<const ComponentRating *>(nullptr);
        for (const ComponentRating &rating : report.ratings) {
            if (rating.kind == ComponentKind::Cpu) {
                cpuRating = &rating;
                break;
            }
        }
        expect(cpuRating != nullptr && cpuRating->tier == MarketTier::S, "live_14700hx_tier_s");
    }

    for (const GpuAdapterSnapshot &gpu : hardware.gpus) {
        if (gpu.software) {
            continue;
        }
        expect(!gpu.name.contains(QStringLiteral("Basic Render"), Qt::CaseInsensitive),
               "live_gpu_not_basic_render");
        if (HardwareTierAnalyzer::gpuLooksMobile(gpu.name)) {
            expect(HardwareTierAnalyzer::gpuIdentityKey(gpu.name).contains(QStringLiteral("laptop")),
                   "live_mobile_gpu_key_has_laptop");
            expect(!HardwareTierAnalyzer::gpuLooksDesktop(gpu.name), "live_mobile_gpu_not_desktop");
        }
        if (gpu.name.contains(QStringLiteral("4070"), Qt::CaseInsensitive)
            && HardwareTierAnalyzer::gpuLooksMobile(gpu.name)) {
            expect(HardwareTierAnalyzer(catalog).rateGpu(gpu).tier == MarketTier::A,
                   "live_4070_laptop_is_a");
        }
    }
    expect(hardware.gpus.size() >= 1, "live_gpu_enumerated");

    bool nvmeRatedAsHdd = false;
    for (const DiskSnapshot &disk : hardware.disks) {
        const ComponentRating storage = HardwareTierAnalyzer(catalog).rateStorage(disk);
        const QString blob = (disk.model + disk.busType).toLower();
        if (blob.contains(QStringLiteral("nvme")) && storage.tier == MarketTier::F) {
            nvmeRatedAsHdd = true;
        }
        if (disk.mediaKind.compare(QStringLiteral("HDD"), Qt::CaseInsensitive) == 0) {
            expect(storage.tier == MarketTier::F, "live_hdd_is_f");
        }
    }
    expect(!nvmeRatedAsHdd, "live_nvme_not_rated_as_hdd");
    expect(!hardware.biosVendor.isEmpty() || !hardware.biosVersion.isEmpty(), "live_bios_detected");
    expect(!hardware.boardManufacturer.isEmpty() || !hardware.boardProduct.isEmpty(),
           "live_motherboard_detected");
    if (!hardware.ramType.isEmpty()) {
        const QString ramKey = HardwareTierAnalyzer::ramTypeKey(hardware.ramType);
        expect(ramKey.contains(QStringLiteral("DDR")), "live_ram_type_family", ramKey);
        expect(ramKey != QStringLiteral("LPDDR5") || hardware.ramType.contains(QStringLiteral("LPDDR"), Qt::CaseInsensitive),
               "live_lpddr_not_misread");
    }
    for (const EnumeratedDevice &fan : hardware.coolingDevices) {
        expect(!fan.name.trimmed().isEmpty(), "live_cooling_has_name");
    }

    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
