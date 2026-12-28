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

HardwareTierCatalog testCatalog()
{
    HardwareTierCatalog catalog;
    QString error;
    const bool ok = catalog.loadFromJson(QByteArray(
        "{"
        "\"asOf\":\"2026-12-26\","
        "\"source\":\"test catalog\","
        "\"updateUrl\":\"\","
        "\"staleAfterDays\":180,"
        "\"aliases\":{"
        "\"cpu:i7 14700hx\":\"S\","
        "\"gpu:rtx 4070\":\"A\","
        "\"gpu:gtx 1050\":\"F\""
        "}"
        "}"));
    expect(ok, "catalog_loads", error);
    return catalog;
}

const ComponentRating *findKind(const HardwareTierReport &report, ComponentKind kind)
{
    for (const ComponentRating &rating : report.ratings) {
        if (rating.kind == kind) {
            return &rating;
        }
    }
    return nullptr;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LaptopCheckTierTests"));

    expect(HardwareTierAnalyzer::cpuIdentityKey(QStringLiteral("Intel(R) Core(TM) i7-14700HX"))
               == QStringLiteral("i7 14700hx"),
           "identify_i7_14700hx");
    expect(HardwareTierAnalyzer::gpuIdentityKey(QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU"))
               == QStringLiteral("rtx 4070 laptop"),
           "identify_rtx_4070");
    expect(HardwareTierAnalyzer::cpuIdentityKey(QStringLiteral("AMD Ryzen 7 5800H"))
               .contains(QStringLiteral("5800h")),
           "identify_ryzen_5800h");

    const HardwareTierCatalog catalog = testCatalog();
    HardwareTierAnalyzer analyzer(catalog);

    const ComponentRating cpu = analyzer.rateCpu(QStringLiteral("Intel Core i7-14700HX"), 20, 28);
    expect(cpu.identified, "cpu_14700hx_identified");
    expect(cpu.tier == MarketTier::S, "cpu_14700hx_is_s",
           QStringLiteral("tier=%1").arg(marketTierLabel(cpu.tier)));

    GpuAdapterSnapshot rtx4070;
    rtx4070.name = QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU");
    rtx4070.fromDxgi = true;
    rtx4070.dedicatedVideoMemory = 8334082048ull;
    const ComponentRating gpu = analyzer.rateGpu(rtx4070);
    expect(gpu.identified, "gpu_4070_identified");
    expect(gpu.tier == MarketTier::A, "gpu_4070_is_a",
           QStringLiteral("tier=%1").arg(marketTierLabel(gpu.tier)));

    GpuAdapterSnapshot gtx;
    gtx.name = QStringLiteral("NVIDIA GeForce GTX 1050");
    const ComponentRating oldGpu = analyzer.rateGpu(gtx);
    expect(oldGpu.tier == MarketTier::F, "gtx_1050_is_f",
           QStringLiteral("tier=%1").arg(marketTierLabel(oldGpu.tier)));

    const ComponentRating ram32 = analyzer.rateRam(32ull * 1024 * 1024 * 1024, QStringLiteral("DDR5"), 5600);
    expect(ram32.identified && ram32.tier == MarketTier::A, "ram_32_ddr5_is_a",
           QStringLiteral("tier=%1").arg(marketTierLabel(ram32.tier)));

    const ComponentRating ram8 = analyzer.rateRam(8ull * 1024 * 1024 * 1024, QStringLiteral("DDR4"), 2400);
    expect(ram8.tier == MarketTier::D || ram8.tier == MarketTier::E, "ram_8gb_is_weak",
           QStringLiteral("tier=%1").arg(marketTierLabel(ram8.tier)));

    DiskSnapshot nvme;
    nvme.model = QStringLiteral("WD PC SN560 SDDPNQE-1T00");
    nvme.mediaKind = QStringLiteral("SSD");
    nvme.busType = QStringLiteral("NVMe");
    nvme.sizeBytes = 1000204886016ull;
    const ComponentRating ssd = analyzer.rateStorage(nvme);
    expect(ssd.identified && ssd.tier == MarketTier::B, "nvme_1tb_is_b",
           QStringLiteral("tier=%1").arg(marketTierLabel(ssd.tier)));

    DiskSnapshot hdd;
    hdd.model = QStringLiteral("ST1000LM048");
    hdd.mediaKind = QStringLiteral("HDD");
    hdd.mediaType = QStringLiteral("Fixed hard disk media");
    hdd.sizeBytes = 1000204886016ull;
    const ComponentRating hddRating = analyzer.rateStorage(hdd);
    expect(hddRating.tier == MarketTier::F, "hdd_is_f",
           QStringLiteral("tier=%1").arg(marketTierLabel(hddRating.tier)));

    DisplaySnapshot display;
    display.width = 1920;
    display.height = 1080;
    display.refreshHz = 144;
    const ComponentRating screen = analyzer.rateDisplay(display);
    expect(screen.identified && screen.tier == MarketTier::B, "fhd_144_is_b",
           QStringLiteral("tier=%1").arg(marketTierLabel(screen.tier)));

    const ComponentRating unknownCpu = analyzer.rateCpu({}, 0, 0);
    expect(!unknownCpu.identified && unknownCpu.tier == MarketTier::Unrated, "unknown_cpu_unrated");

    GpuAdapterSnapshot emptyGpu;
    const ComponentRating unknownGpu = analyzer.rateGpu(emptyGpu);
    expect(!unknownGpu.identified, "unknown_gpu_unrated");

    HardwareSnapshot machine;
    machine.collected = true;
    machine.cpuName = QStringLiteral("Intel Core i7-14700HX");
    machine.cpuCores = 20;
    machine.cpuLogicalProcessors = 28;
    machine.ramBytes = 34119544832ull;
    machine.ramType = QStringLiteral("DDR5");
    MemoryModuleSnapshot module;
    module.speedMHz = 5600;
    machine.memoryModules << module;
    machine.gpus << rtx4070;
    machine.disks << nvme;
    machine.displays << display;

    const HardwareTierReport report = analyzer.analyze(machine);
    const auto *cpuR = findKind(report, ComponentKind::Cpu);
    const auto *gpuR = findKind(report, ComponentKind::Gpu);
    const auto *ramR = findKind(report, ComponentKind::Ram);
    const auto *ssdR = findKind(report, ComponentKind::Storage);
    expect(cpuR && cpuR->tier == MarketTier::S, "full_machine_cpu_s");
    expect(gpuR && gpuR->tier == MarketTier::A, "full_machine_gpu_a");
    expect(ramR && ramR->tier == MarketTier::A, "full_machine_ram_a");
    expect(ssdR && ssdR->tier == MarketTier::B, "full_machine_ssd_b");
    expect(cpuR && gpuR && cpuR->tier != gpuR->tier, "cpu_and_gpu_rated_separately");
    expect(report.catalogDate == QDate(2026, 12, 26), "catalog_date_preserved");

    HardwareSnapshot empty;
    empty.collected = true;
    const HardwareTierReport emptyReport = analyzer.analyze(empty);
    expect(emptyReport.ratings.isEmpty(), "empty_hardware_has_no_invented_cards");
    bool anyInvented = false;
    for (const ComponentRating &rating : emptyReport.ratings) {
        if (!rating.identified && rating.tier != MarketTier::Unrated) {
            anyInvented = true;
        }
    }
    expect(!anyInvented, "unidentified_does_not_get_fake_tier");

    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
