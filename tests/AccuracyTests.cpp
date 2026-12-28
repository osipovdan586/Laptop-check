#include "HardwareComparison/HardwareComparison.h"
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

HardwareTierCatalog catalog()
{
    HardwareTierCatalog loaded;
    loaded.loadFromJson(QByteArray(
        "{"
        "\"asOf\":\"2026-12-26\","
        "\"source\":\"accuracy tests\","
        "\"staleAfterDays\":180,"
        "\"aliases\":{"
        "\"cpu:i7 14700hx\":\"S\","
        "\"cpu:i5 1135g7\":\"D\","
        "\"cpu:ryzen 7 5800h\":\"C\","
        "\"gpu:rtx 4070 laptop\":\"A\","
        "\"gpu:rtx 4070 desktop\":\"S\","
        "\"gpu:rtx 4070\":\"A\","
        "\"gpu:gtx 1650\":\"E\","
        "\"gpu:gtx 1050\":\"F\""
        "}}"));
    return loaded;
}

ComparisonOutcome fieldOutcome(const ComparisonReport &report, const QString &field)
{
    for (const ComparisonItem &item : report.items) {
        if (item.field == field) {
            return item.outcome;
        }
    }
    return ComparisonOutcome::Skipped;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LaptopCheckAccuracyTests"));
    HardwareTierAnalyzer analyzer(catalog());

    expect(HardwareTierAnalyzer::cpuIdentityKey(QStringLiteral("Intel(R) Core(TM) i7-14700HX"))
               == QStringLiteral("i7 14700hx"),
           "cpu_14700hx_key");
    expect(HardwareTierAnalyzer::cpuIdentityKey(QStringLiteral("13th Gen Intel(R) Core(TM) i7-13700H"))
               .contains(QStringLiteral("13700h")),
           "cpu_13700h_key");
    expect(analyzer.rateCpu(QStringLiteral("Intel Core i7-14700HX"), 20, 28).tier == MarketTier::S,
           "cpu_14700hx_tier_s");
    expect(analyzer.rateCpu(QStringLiteral("Intel Core i5-1135G7"), 4, 8).tier == MarketTier::D,
           "cpu_1135g7_tier_d");
    expect(analyzer.rateCpu(QStringLiteral("AMD Ryzen 7 5800H"), 8, 16).tier == MarketTier::C,
           "cpu_5800h_tier_c");

    const ComponentRating oldManyCore =
        analyzer.rateCpu(QStringLiteral("Intel Xeon E5-2698 v4"), 20, 40);
    expect(oldManyCore.identified, "old_xeon_identified");
    expect(oldManyCore.tier != MarketTier::S, "old_20core_not_forced_s",
           QStringLiteral("tier=%1").arg(marketTierLabel(oldManyCore.tier)));

    expect(HardwareTierAnalyzer::gpuLooksMobile(QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU")),
           "rtx_4070_laptop_is_mobile");
    expect(!HardwareTierAnalyzer::gpuLooksDesktop(QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU")),
           "rtx_4070_laptop_not_desktop");
    expect(HardwareTierAnalyzer::gpuIdentityKey(QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU"))
               == QStringLiteral("rtx 4070 laptop"),
           "rtx_4070_laptop_key");
    expect(HardwareTierAnalyzer::gpuIdentityKey(QStringLiteral("NVIDIA GeForce RTX 4070 Founders Edition"))
               == QStringLiteral("rtx 4070 desktop"),
           "rtx_4070_desktop_key");
    expect(HardwareTierAnalyzer::gpuIdentityKey(QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU"))
               != HardwareTierAnalyzer::gpuIdentityKey(QStringLiteral("NVIDIA GeForce RTX 4070 Founders Edition")),
           "mobile_and_desktop_gpu_keys_differ");

    GpuAdapterSnapshot laptop4070;
    laptop4070.name = QStringLiteral("NVIDIA GeForce RTX 4070 Laptop GPU");
    laptop4070.dedicatedVideoMemory = 8ull * 1024 * 1024 * 1024;
    laptop4070.fromDxgi = true;
    GpuAdapterSnapshot desktop4070;
    desktop4070.name = QStringLiteral("NVIDIA GeForce RTX 4070 Founders Edition");
    desktop4070.dedicatedVideoMemory = 12ull * 1024 * 1024 * 1024;
    desktop4070.fromDxgi = true;
    expect(analyzer.rateGpu(laptop4070).tier == MarketTier::A, "laptop_4070_is_a");
    expect(analyzer.rateGpu(desktop4070).tier == MarketTier::S, "desktop_4070_is_s");
    expect(analyzer.rateGpu(laptop4070).tier != analyzer.rateGpu(desktop4070).tier,
           "laptop_desktop_4070_different_tiers");

    GpuAdapterSnapshot uhd;
    uhd.name = QStringLiteral("Intel(R) UHD Graphics");
    expect(analyzer.rateGpu(uhd).identified, "uhd_identified");
    expect(analyzer.rateGpu(uhd).tier == MarketTier::E || analyzer.rateGpu(uhd).tier == MarketTier::F,
           "uhd_is_weak",
           QStringLiteral("tier=%1").arg(marketTierLabel(analyzer.rateGpu(uhd).tier)));

    HardwareSnapshot dualGpu;
    dualGpu.collected = true;
    dualGpu.cpuName = QStringLiteral("Intel Core i7-14700HX");
    dualGpu.cpuCores = 20;
    dualGpu.gpus << laptop4070 << uhd;
    const HardwareTierReport dual = analyzer.analyze(dualGpu);
    int gpuCards = 0;
    bool hasDiscreteTitle = false;
    bool hasIgpuTitle = false;
    for (const ComponentRating &rating : dual.ratings) {
        if (rating.kind == ComponentKind::Gpu) {
            ++gpuCards;
            if (rating.title.contains(QStringLiteral("Discrete"))) {
                hasDiscreteTitle = true;
            }
            if (rating.title.contains(QStringLiteral("Integrated"))) {
                hasIgpuTitle = true;
            }
        }
    }
    expect(gpuCards == 2, "both_gpus_rated");
    expect(hasDiscreteTitle && hasIgpuTitle, "discrete_and_igpu_titles");

    expect(HardwareTierAnalyzer::ramTypeKey(QStringLiteral("LPDDR5")) == QStringLiteral("LPDDR5"),
           "lpddr5_not_classified_as_ddr5");
    expect(HardwareTierAnalyzer::ramTypeKey(QStringLiteral("DDR5")) == QStringLiteral("DDR5"),
           "ddr5_key");
    expect(HardwareTierAnalyzer::ramTypeKey(QStringLiteral("LPDDR5"))
               != HardwareTierAnalyzer::ramTypeKey(QStringLiteral("DDR5")),
           "lpddr5_differs_from_ddr5");
    expect(analyzer.rateRam(32ull * 1024 * 1024 * 1024, QStringLiteral("DDR5"), 5600).tier == MarketTier::A,
           "ram_32_ddr5_a");

    DiskSnapshot nvmeScsi;
    nvmeScsi.model = QStringLiteral("NVMe WD PC SN560 SDDPNQE-1T00-1032");
    nvmeScsi.interfaceType = QStringLiteral("SCSI");
    nvmeScsi.mediaType = QStringLiteral("Fixed hard disk media");
    nvmeScsi.sizeBytes = 1000204886016ull;
    const ComponentRating nvmeFromModel = analyzer.rateStorage(nvmeScsi);
    expect(nvmeFromModel.tier != MarketTier::F, "nvme_not_rated_as_hdd",
           QStringLiteral("tier=%1").arg(marketTierLabel(nvmeFromModel.tier)));
    expect(nvmeFromModel.tier == MarketTier::B || nvmeFromModel.tier == MarketTier::A,
           "nvme_1tb_is_upper_mid",
           QStringLiteral("tier=%1").arg(marketTierLabel(nvmeFromModel.tier)));

    DiskSnapshot sataSsd;
    sataSsd.model = QStringLiteral("Samsung SSD 860");
    sataSsd.mediaKind = QStringLiteral("SSD");
    sataSsd.busType = QStringLiteral("SATA");
    sataSsd.mediaType = QStringLiteral("Fixed hard disk media");
    sataSsd.sizeBytes = 500107862016ull;
    const ComponentRating sataRating = analyzer.rateStorage(sataSsd);
    expect(sataRating.tier != MarketTier::F, "sata_ssd_not_hdd");

    DiskSnapshot hdd;
    hdd.model = QStringLiteral("ST1000LM048");
    hdd.mediaKind = QStringLiteral("HDD");
    hdd.sizeBytes = 1000204886016ull;
    expect(analyzer.rateStorage(hdd).tier == MarketTier::F, "hdd_is_f");

    expect(analyzer.rateCpu(QStringLiteral("Intel Core i7-14700HX"), 20, 28).tier == MarketTier::S, "tier_s_reachable");
    expect(analyzer.rateGpu(laptop4070).tier == MarketTier::A, "tier_a_reachable");
    DiskSnapshot nvmeBus;
    nvmeBus.model = QStringLiteral("WD PC SN560");
    nvmeBus.busType = QStringLiteral("NVMe");
    nvmeBus.mediaKind = QStringLiteral("SSD");
    nvmeBus.sizeBytes = 1000204886016ull;
    expect(analyzer.rateStorage(nvmeBus).tier == MarketTier::B, "tier_b_reachable");
    expect(analyzer.rateCpu(QStringLiteral("AMD Ryzen 7 5800H"), 8, 16).tier == MarketTier::C, "tier_c_reachable");
    expect(analyzer.rateCpu(QStringLiteral("Intel Core i5-1135G7"), 4, 8).tier == MarketTier::D, "tier_d_reachable");
    GpuAdapterSnapshot gtx1650;
    gtx1650.name = QStringLiteral("NVIDIA GeForce GTX 1650");
    expect(analyzer.rateGpu(gtx1650).tier == MarketTier::E, "tier_e_reachable");
    GpuAdapterSnapshot gtx1050;
    gtx1050.name = QStringLiteral("NVIDIA GeForce GTX 1050");
    expect(analyzer.rateGpu(gtx1050).tier == MarketTier::F, "tier_f_reachable");

    HardwareComparison comparison;
    ClaimedSpecs claimed;
    claimed.cpu = QStringLiteral("Intel Core i7-14700HX");
    claimed.gpu = QStringLiteral("RTX 4070 Laptop");
    claimed.ram = QStringLiteral("32 GB");
    claimed.ramType = QStringLiteral("DDR5");
    HardwareSnapshot machine;
    machine.cpuName = QStringLiteral("Intel(R) Core(TM) i7-14700HX");
    machine.gpus << laptop4070;
    machine.ramBytes = 32ull * 1024 * 1024 * 1024;
    machine.ramType = QStringLiteral("DDR5");
    const ComparisonReport match = comparison.compare(claimed, machine);
    expect(fieldOutcome(match, QStringLiteral("CPU")) == ComparisonOutcome::Match, "compare_cpu_match");
    expect(fieldOutcome(match, QStringLiteral("GPU")) == ComparisonOutcome::Match, "compare_laptop_gpu_match");
    expect(fieldOutcome(match, QStringLiteral("Memory type")) == ComparisonOutcome::Match, "compare_ddr5_match");

    ClaimedSpecs desktopClaim = claimed;
    desktopClaim.gpu = QStringLiteral("RTX 4070 Founders Edition");
    const ComparisonReport gpuForm = comparison.compare(desktopClaim, machine);
    expect(fieldOutcome(gpuForm, QStringLiteral("GPU")) == ComparisonOutcome::Mismatch,
           "compare_desktop_vs_laptop_gpu_mismatch");

    ClaimedSpecs lpddrClaim = claimed;
    lpddrClaim.ramType = QStringLiteral("LPDDR5");
    const ComparisonReport ramType = comparison.compare(lpddrClaim, machine);
    expect(fieldOutcome(ramType, QStringLiteral("Memory type")) == ComparisonOutcome::Mismatch,
           "compare_lpddr5_vs_ddr5_mismatch");

    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
