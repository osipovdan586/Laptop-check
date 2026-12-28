#include "HardwareTier/HardwareTier.h"

#include <QtGlobal>
#include <QRegularExpression>
#include "i18n/I18n.h"

namespace lc {
namespace {

bool looksSoftwareGpu(const GpuAdapterSnapshot &gpu)
{
    if (gpu.software) {
        return true;
    }
    const QString name = gpu.name.toLower();
    return name.contains(QStringLiteral("basic render"))
        || name.contains(QStringLiteral("remote display"))
        || name.contains(QStringLiteral("microsoft hyper-v"))
        || name.contains(QStringLiteral("virtual"));
}

int cpuGeneration(const QString &norm)
{
    const QRegularExpression intel(QStringLiteral("i[3579]\\s*(\\d{4,5})"));
    const auto intelMatch = intel.match(norm);
    if (intelMatch.hasMatch()) {
        const int model = intelMatch.captured(1).left(2).toInt();
        if (model >= 10 && model <= 16) {
            return model;
        }
        if (model >= 800 && model <= 999) {
            return model / 100;
        }
    }
    const QRegularExpression ultra(QStringLiteral("ultra\\s*[579]\\s*(\\d{3})"));
    const auto ultraMatch = ultra.match(norm);
    if (ultraMatch.hasMatch()) {
        const int model = ultraMatch.captured(1).toInt();
        if (model >= 200) {
            return 15;
        }
        if (model >= 100) {
            return 14;
        }
    }
    const QRegularExpression ryzen(QStringLiteral("(?:ryzen|r[3579])\\s*[3579]?\\s*(\\d{4})"));
    const auto ryzenMatch = ryzen.match(norm);
    if (ryzenMatch.hasMatch()) {
        return ryzenMatch.captured(1).left(1).toInt();
    }
    return 0;
}

bool cpuHighPower(const QString &norm)
{
    return norm.contains(QStringLiteral("hx"))
        || norm.contains(QStringLiteral("hk"))
        || norm.contains(QStringLiteral("hx "));
}

bool cpuMainstreamH(const QString &norm)
{
    return norm.contains(QStringLiteral(" hs"))
        || norm.contains(QStringLiteral("h "))
        || norm.endsWith(QLatin1Char('h'))
        || norm.contains(QStringLiteral("  h"));
}

MarketTier clampTier(int rank)
{
    if (rank <= 0) {
        return MarketTier::S;
    }
    if (rank == 1) {
        return MarketTier::A;
    }
    if (rank == 2) {
        return MarketTier::B;
    }
    if (rank == 3) {
        return MarketTier::C;
    }
    if (rank == 4) {
        return MarketTier::D;
    }
    if (rank == 5) {
        return MarketTier::E;
    }
    return MarketTier::F;
}

bool looksNvme(const DiskSnapshot &disk)
{
    const QString blob = (disk.model + QLatin1Char(' ') + disk.mediaKind + QLatin1Char(' ') + disk.busType
                          + QLatin1Char(' ') + disk.interfaceType)
                             .toLower();
    return blob.contains(QStringLiteral("nvme"))
        || disk.busType.compare(QStringLiteral("NVMe"), Qt::CaseInsensitive) == 0;
}

bool looksSsd(const DiskSnapshot &disk)
{
    if (looksNvme(disk)) {
        return true;
    }
    if (disk.mediaKind.compare(QStringLiteral("SSD"), Qt::CaseInsensitive) == 0) {
        return true;
    }
    const QString blob = (disk.model + QLatin1Char(' ') + disk.mediaKind + QLatin1Char(' ') + disk.busType).toLower();
    return blob.contains(QStringLiteral("ssd")) && !blob.contains(QStringLiteral("hdd"));
}

bool looksHdd(const DiskSnapshot &disk)
{
    if (looksSsd(disk) || looksNvme(disk)) {
        return false;
    }
    if (disk.mediaKind.compare(QStringLiteral("HDD"), Qt::CaseInsensitive) == 0) {
        return true;
    }
    const QString blob = (disk.model + QLatin1Char(' ') + disk.mediaKind).toLower();
    return blob.contains(QStringLiteral("hdd")) || blob.contains(QStringLiteral("rotational"));
}

} // namespace

HardwareTierAnalyzer::HardwareTierAnalyzer(HardwareTierCatalog catalog)
    : m_catalog(std::move(catalog))
{
}

QString HardwareTierAnalyzer::normalizeName(const QString &value)
{
    QString text = value.toLower().trimmed();
    text.replace(QStringLiteral("(r)"), QString());
    text.replace(QStringLiteral("(tm)"), QString());
    text.replace(QChar(0x00AE), QChar());
    text.replace(QChar(0x2122), QChar());
    text.replace(QLatin1Char('-'), QLatin1Char(' '));
    text.replace(QLatin1Char('_'), QLatin1Char(' '));
    while (text.contains(QStringLiteral("  "))) {
        text.replace(QStringLiteral("  "), QStringLiteral(" "));
    }
    return text.trimmed();
}

QString HardwareTierAnalyzer::cpuIdentityKey(const QString &name)
{
    const QString value = normalizeName(name);
    const QRegularExpression intel(QStringLiteral(
        "(i[3579]|ultra\\s*[579]|celeron|pentium)\\s*(\\d{3,5}\\s*[a-z]{0,4})"));
    const auto intelMatch = intel.match(value);
    if (intelMatch.hasMatch()) {
        return normalizeName(intelMatch.captured(1) + QLatin1Char(' ') + intelMatch.captured(2));
    }
    const QRegularExpression amd(QStringLiteral(
        "(ryzen\\s*ai\\s*[579]|ryzen\\s*[3579]|r[3579])\\s*(\\d{3,5}\\s*[a-z]{0,4})"));
    const auto amdMatch = amd.match(value);
    if (amdMatch.hasMatch()) {
        return normalizeName(amdMatch.captured(1) + QLatin1Char(' ') + amdMatch.captured(2));
    }
    return value;
}

bool HardwareTierAnalyzer::gpuLooksMobile(const QString &name)
{
    const QString value = normalizeName(name);
    return value.contains(QStringLiteral("laptop"))
        || value.contains(QStringLiteral("max-q"))
        || value.contains(QStringLiteral("max q"))
        || value.contains(QStringLiteral("maxq"))
        || value.contains(QStringLiteral("mobile"))
        || value.contains(QStringLiteral(" notebook"));
}

bool HardwareTierAnalyzer::gpuLooksDesktop(const QString &name)
{
    const QString value = normalizeName(name);
    if (gpuLooksMobile(name)) {
        return false;
    }
    const QRegularExpression founders(QStringLiteral("\\bfe\\b"));
    return value.contains(QStringLiteral("desktop"))
        || value.contains(QStringLiteral("founders edition"))
        || founders.match(value).hasMatch();
}

QString HardwareTierAnalyzer::ramTypeKey(const QString &type)
{
    const QString lower = type.toLower();
    if (lower.contains(QStringLiteral("lpddr5"))) {
        return QStringLiteral("LPDDR5");
    }
    if (lower.contains(QStringLiteral("lpddr4"))) {
        return QStringLiteral("LPDDR4");
    }
    if (lower.contains(QStringLiteral("lpddr3"))) {
        return QStringLiteral("LPDDR3");
    }
    if (lower.contains(QStringLiteral("ddr5"))) {
        return QStringLiteral("DDR5");
    }
    if (lower.contains(QStringLiteral("ddr4"))) {
        return QStringLiteral("DDR4");
    }
    if (lower.contains(QStringLiteral("ddr3"))) {
        return QStringLiteral("DDR3");
    }
    return type.trimmed().toUpper();
}

QString HardwareTierAnalyzer::gpuIdentityKey(const QString &name)
{
    const QString value = normalizeName(name);
    const QRegularExpression rx(QStringLiteral(
        "(rtx|gtx|rx|arc|uhd|iris xe|iris)\\s*(\\d{3,5})\\s*(ti|super)?"));
    const auto match = rx.match(value);
    QString key;
    if (match.hasMatch()) {
        key = normalizeName(match.captured(1) + QLatin1Char(' ') + match.captured(2)
                            + (match.captured(3).isEmpty() ? QString() : QLatin1Char(' ') + match.captured(3)));
    } else if (value.contains(QStringLiteral("radeon 890m"))) {
        key = QStringLiteral("890m");
    } else if (value.contains(QStringLiteral("radeon 780m"))) {
        key = QStringLiteral("780m");
    } else if (value.contains(QStringLiteral("radeon 680m"))) {
        key = QStringLiteral("680m");
    } else {
        return value;
    }
    if (gpuLooksMobile(name)) {
        key += QStringLiteral(" laptop");
    } else if (gpuLooksDesktop(name)) {
        key += QStringLiteral(" desktop");
    }
    return key;
}

MarketTier HardwareTierAnalyzer::applyAlias(ComponentKind kind, const QString &key, MarketTier fallback) const
{
    if (const auto alias = m_catalog.lookup(kind, key)) {
        return *alias;
    }
    if (key.endsWith(QStringLiteral(" laptop"))) {
        if (const auto alias = m_catalog.lookup(kind, key.chopped(7))) {
            return *alias;
        }
    } else if (key.endsWith(QStringLiteral(" desktop"))) {
        if (const auto alias = m_catalog.lookup(kind, key.chopped(8))) {
            return *alias;
        }
    }
    return fallback;
}

ComponentRating HardwareTierAnalyzer::unrated(ComponentKind kind, const QString &title, const QString &why) const
{
    ComponentRating rating;
    rating.kind = kind;
    rating.kindTitle = componentKindTitle(kind);
    rating.title = title;
    rating.model = I18n::t("Unable to determine locale");
    rating.tier = MarketTier::Unrated;
    rating.tierTitle = marketTierTitle(MarketTier::Unrated);
    rating.explanation = why;
    rating.relativePerformance = I18n::t("Without a model, it cannot be compared with modern counterparts.");
    rating.tasks = I18n::t("Task estimation is not available until there is a valid component name.");
    rating.relevance2026 = I18n::t("Relevance is not displayed without identification.");
    rating.evidence = why;
    rating.matchSource = I18n::t("not recognized");
    rating.identified = false;
    return rating;
}

ComponentRating HardwareTierAnalyzer::finish(ComponentRating rating, MarketTier tier, const QString &matchSource) const
{
    rating.tier = tier;
    rating.tierTitle = marketTierTitle(tier);
    rating.matchSource = matchSource;
    rating.identified = true;
    rating.ratingApplicable = true;
    return rating;
}

ComponentRating HardwareTierAnalyzer::rateCpu(const QString &name, int cores, int threads) const
{
    if (name.trimmed().isEmpty()) {
        return unrated(ComponentKind::Cpu,
                       I18n::t("CPU"),
                       I18n::t("Windows did not return the processor model."));
    }

    ComponentRating rating;
    rating.id = QStringLiteral("cpu");
    rating.kind = ComponentKind::Cpu;
    rating.kindTitle = componentKindTitle(ComponentKind::Cpu);
    rating.title = I18n::t("CPU");
    rating.model = name.trimmed();
    rating.evidence = I18n::t("Model: %1", name.trimmed());
    if (cores > 0) {
        rating.evidence += I18n::t(". Cores: %1, threads: %2").arg(cores).arg(threads);
    }

    const QString key = cpuIdentityKey(name);
    const QString norm = normalizeName(name);
    const int gen = cpuGeneration(norm);
    const bool hx = cpuHighPower(norm);
    const bool ultra = norm.contains(QStringLiteral("ultra"));
    const bool ryzenAi = norm.contains(QStringLiteral("ryzen ai"));
    int rank = 3;

    if (norm.contains(QStringLiteral("celeron")) || norm.contains(QStringLiteral("pentium"))
        || norm.contains(QStringLiteral("atom")) || norm.contains(QStringLiteral("n100"))
        || norm.contains(QStringLiteral("n200"))) {
        rank = 6;
    } else if (ryzenAi || (ultra && gen >= 15 && hx)) {
        rank = 0;
    } else if (ultra && gen >= 15) {
        rank = 1;
    } else if (ultra && gen >= 14) {
        rank = hx ? 1 : 2;
    } else if (norm.contains(QStringLiteral("ryzen"))) {
        if (gen >= 9 || (gen >= 7 && hx)) {
            rank = 0;
        } else if (gen >= 7) {
            rank = 1;
        } else if (gen >= 6) {
            rank = 2;
        } else if (gen >= 5) {
            rank = 3;
        } else if (gen >= 4) {
            rank = 4;
        } else {
            rank = 5;
        }
    } else if (gen >= 14 && hx) {
        rank = 0;
    } else if (gen >= 14) {
        rank = 1;
    } else if (gen >= 13 && hx) {
        rank = 1;
    } else if (gen >= 13) {
        rank = 2;
    } else if (gen >= 12) {
        rank = hx || cpuMainstreamH(norm) ? 2 : 3;
    } else if (gen >= 11) {
        rank = 3;
    } else if (gen >= 10) {
        rank = 4;
    } else if (gen >= 8) {
        rank = 5;
    } else if (gen > 0) {
        rank = 6;
    } else {
        rank = 3;
    }

    if (cores >= 20) {
        if (gen >= 13 || hx) {
            rank = qMin(rank, 0);
        } else if (gen >= 10) {
            rank = qMin(rank, 2);
        }
    } else if (cores >= 14 && (gen >= 12 || hx)) {
        rank = qMin(rank, 1);
    } else if (cores > 0 && cores <= 2) {
        rank = qMax(rank, 5);
    } else if (cores > 0 && cores <= 4) {
        rank = qMax(rank, 4);
    }

    MarketTier tier = applyAlias(ComponentKind::Cpu, key, clampTier(rank));
    rating.explanation = I18n::t("%1 — %2. Rated by model, generation, and core layout; no invented Cinebench scores.")
                             .arg(rating.model, marketTierTitle(tier));
    if (cores >= 16) {
        rating.relativePerformance = I18n::t("Multithreaded performance matches the top laptop segment for 2024–2026. Single-thread speed depends on generation; newer Core Ultra 200HX and Ryzen AI 300 lines lead.");
    } else if (tier == MarketTier::S || tier == MarketTier::A) {
        rating.relativePerformance = I18n::t("Modern laptop CPU: handles heavy 2026 workloads well. Current flagships are slightly ahead, but the gap does not make this model obsolete.");
    } else if (tier == MarketTier::B || tier == MarketTier::C) {
        rating.relativePerformance = I18n::t("Mid or good versus current 2026 laptops. Fine for office and study; not ideal for heavy editing or new AAA games.");
    } else {
        rating.relativePerformance = I18n::t("By 2026 standards the CPU lags current mobile lines. New apps and multitasking will hit core and architecture limits.");
    }
    rating.tasks = (tier == MarketTier::S || tier == MarketTier::A)
        ? I18n::t("Gaming, editing, development, virtualization, everyday multitasking.")
        : (tier == MarketTier::B || tier == MarketTier::C)
              ? I18n::t("Office, browser, studying, undemanding games, light video editing.")
              : I18n::t("Light office and web. Modern games and heavy suites only with caveats.");
    rating.relevance2026 = (static_cast<int>(tier) <= static_cast<int>(MarketTier::B))
        ? I18n::t("In 2026 this configuration remains relevant for used purchase and daily use.")
        : I18n::t("In 2026 this is an aging platform. Judge price and your workloads.");
    return finish(rating, tier, m_catalog.lookup(ComponentKind::Cpu, key)
                                    ? I18n::t("catalogue + identification")
                                    : I18n::t("generation identification"));
}

ComponentRating HardwareTierAnalyzer::rateGpu(const GpuAdapterSnapshot &gpu) const
{
    if (gpu.name.trimmed().isEmpty() || looksSoftwareGpu(gpu)) {
        return unrated(ComponentKind::Gpu,
                       I18n::t("GPU"),
                       I18n::t("The discrete or integrated adapter has not been identified."));
    }

    ComponentRating rating;
    rating.id = QStringLiteral("gpu.") + gpuIdentityKey(gpu.name);
    rating.kind = ComponentKind::Gpu;
    rating.kindTitle = componentKindTitle(ComponentKind::Gpu);
    rating.title = I18n::t("GPU");
    rating.model = gpu.name.trimmed();
    rating.evidence = I18n::t("Model: %1", gpu.name);
    if (gpu.fromDxgi) {
        rating.evidence += I18n::t(". Allocated DXGI memory: %1").arg(formatBytes(gpu.dedicatedVideoMemory));
    }

    const QString key = gpuIdentityKey(gpu.name);
    const QString norm = normalizeName(gpu.name);
    const QRegularExpression numRx(QStringLiteral("(rtx|gtx|rx|arc)\\s*(\\d{3,5})"));
    const auto match = numRx.match(norm);
    int rank = 3;
    bool discrete = false;

    if (match.hasMatch()) {
        discrete = true;
        const QString family = match.captured(1);
        const int number = match.captured(2).toInt();
        const int series = number / 100;
        const int classId = number % 100;
        const bool ti = norm.contains(QStringLiteral(" ti"));
        if (family == QStringLiteral("rtx")) {
            if (series >= 50) {
                rank = classId >= 80 ? 0 : (classId >= 70 || ti ? 0 : (classId >= 60 ? 1 : 2));
            } else if (series >= 40) {
                rank = classId >= 80 ? 0 : (classId >= 70 ? 1 : (classId >= 60 ? 2 : 3));
            } else if (series >= 30) {
                rank = classId >= 80 ? 2 : (classId >= 70 ? 3 : (classId >= 60 ? 3 : 4));
            } else {
                rank = classId >= 80 ? 4 : 5;
            }
            if (gpuLooksDesktop(gpu.name) && series >= 40 && classId >= 70) {
                rank = qMin(rank, 0);
            }
            if (gpuLooksMobile(gpu.name) && series >= 40 && classId >= 70 && classId < 80) {
                rank = qMax(rank, 1);
            }
        } else if (family == QStringLiteral("gtx")) {
            rank = series >= 16 ? 5 : 6;
        } else if (family == QStringLiteral("rx")) {
            if (series >= 800) {
                rank = 1;
            } else if (series >= 700) {
                rank = classId >= 70 ? 1 : 2;
            } else if (series >= 600) {
                rank = 3;
            } else {
                rank = 5;
            }
        } else if (family == QStringLiteral("arc")) {
            rank = series >= 140 || number >= 140 ? 2 : 3;
        }
    } else if (norm.contains(QStringLiteral("890m"))) {
        rank = 2;
    } else if (norm.contains(QStringLiteral("780m")) || norm.contains(QStringLiteral("880m"))) {
        rank = 3;
    } else if (norm.contains(QStringLiteral("680m"))) {
        rank = 3;
    } else if (norm.contains(QStringLiteral("iris xe")) || norm.contains(QStringLiteral("iris plus"))) {
        rank = 4;
    } else if (norm.contains(QStringLiteral("uhd")) || norm.contains(QStringLiteral("hd graphics"))) {
        rank = 5;
    } else if (norm.contains(QStringLiteral("mx350")) || norm.contains(QStringLiteral("mx450"))
               || norm.contains(QStringLiteral("mx"))) {
        rank = 5;
        discrete = true;
    }

    if (discrete && gpu.dedicatedVideoMemory > 0 && gpu.dedicatedVideoMemory < 3ull * 1000 * 1000 * 1000
        && rank <= 2) {
        rank = qMax(rank, 3);
    }

    MarketTier tier = applyAlias(ComponentKind::Gpu, key, clampTier(rank));
    const bool igpu = !discrete && (norm.contains(QStringLiteral("uhd")) || norm.contains(QStringLiteral("iris"))
                                    || norm.contains(QStringLiteral("radeon")) || gpu.dedicatedVideoMemory == 0);
    if (igpu && tier == MarketTier::Unrated) {
        tier = clampTier(rank);
    }
    rating.explanation = I18n::t("%1 — %2. Line, generation, and VRAM (if reported) are considered. Mobile TGP is often not exposed by Windows and is not invented.")
                             .arg(rating.model, marketTierTitle(tier));
    if (tier == MarketTier::S) {
        rating.relativePerformance = I18n::t("Top mobile graphics 2025–2026: modern games at high quality, upscalers, and current APIs.");
        rating.tasks = I18n::t("AAA games, 3D, GPU-accelerated rendering, on-device neural networks.");
        rating.relevance2026 = I18n::t("In 2026, this is a relevant gaming/creative level.");
    } else if (tier == MarketTier::A) {
        rating.relativePerformance = I18n::t("Very strong mobile GPU for 1080p and often 1440p in current games. 50-series flagships are higher, but headroom remains for most tasks.");
        rating.tasks = I18n::t("Modern games, streaming, GPU acceleration in video editing.");
        rating.relevance2026 = I18n::t("Still a very good choice in 2026, especially used.");
    } else if (tier == MarketTier::B) {
        rating.relativePerformance = I18n::t("Solid 1080p gaming. New releases may need medium settings or DLSS/FSR.");
        rating.tasks = I18n::t("Games on high/medium settings, daily graphics, light editing.");
        rating.relevance2026 = I18n::t("It's still relevant for 1080p in 2026, but it's no longer at the top of the market.");
    } else if (tier == MarketTier::C) {
        rating.relativePerformance = I18n::t("Mid tier: older and light games are fine; new AAA needs compromises.");
        rating.tasks = I18n::t("Esports, indie, office, video.");
        rating.relevance2026 = I18n::t("For 2026, this is already a mid-range model. The price should reflect this.");
    } else {
        rating.relativePerformance = I18n::t("Weak or outdated graphics for 2026. Modern games and GPU effects are limited.");
        rating.tasks = I18n::t("Desktop, video, older games. Do not expect new AAA at ultra.");
        rating.relevance2026 = I18n::t("Looks outdated in 2026 if sold as a gaming laptop.");
    }
    return finish(rating, tier, m_catalog.lookup(ComponentKind::Gpu, key)
                                    ? I18n::t("catalogue + identification")
                                    : I18n::t("GPU series identification"));
}

ComponentRating HardwareTierAnalyzer::rateRam(quint64 bytes, const QString &type, quint32 speedMhz) const
{
    if (bytes == 0) {
        return unrated(ComponentKind::Ram,
                       I18n::t("RAM"),
                       I18n::t("The amount of RAM was not obtained."));
    }

    ComponentRating rating;
    rating.id = QStringLiteral("ram");
    rating.kind = ComponentKind::Ram;
    rating.kindTitle = componentKindTitle(ComponentKind::Ram);
    rating.title = I18n::t("RAM");
    const double gib = static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);
    const int approxGb = qRound(bytes / 1.0e9);
    const QString typeName = ramTypeKey(type);
    rating.model = typeName.isEmpty()
        ? formatBytes(bytes)
        : QStringLiteral("%1, %2").arg(formatBytes(bytes), typeName);
    if (speedMhz > 0) {
        rating.model += I18n::t(", %1 MT/s").arg(speedMhz);
    }
    rating.evidence = I18n::t("GlobalMemoryStatusEx: %1 bytes").arg(bytes);
    if (!typeName.isEmpty()) {
        rating.evidence += I18n::t(" Type: %1", typeName);
    }
    if (speedMhz > 0) {
        rating.evidence += I18n::t(". Module frequency: %1").arg(speedMhz);
    }

    int rank = 3;
    if (gib >= 60) {
        rank = 0;
    } else if (gib >= 24) {
        rank = 1;
    } else if (gib >= 14) {
        rank = 2;
    } else if (gib >= 10) {
        rank = 3;
    } else if (gib >= 6) {
        rank = 4;
    } else if (gib >= 3.5) {
        rank = 5;
    } else {
        rank = 6;
    }
    if (typeName.contains(QStringLiteral("DDR3"))) {
        rank = qMax(rank, 5);
    } else if (typeName.contains(QStringLiteral("DDR4")) && rank <= 1) {
        rank = 2;
    }
    if (typeName.contains(QStringLiteral("DDR5")) && rank >= 3 && gib >= 14) {
        rank = qMin(rank, 2);
    }

    const MarketTier tier = clampTier(rank);
    rating.explanation = I18n::t("%1 — %2. For 2026, 16 GB is a practical minimum and 32 GB is comfortable headroom. GB versus GiB difference is not penalized.")
                             .arg(rating.model, marketTierTitle(tier));
    rating.relativePerformance = approxGb >= 32
        ? I18n::t("Headroom for modern OS, browsers, games, and editing without constant memory pressure.")
        : (approxGb >= 16
               ? I18n::t("Enough for most 2026 workloads. Heavy editing and VMs are better with 32 GB.")
               : I18n::t("For the latest versions of Windows and the browser, the space is already tight."));
    rating.tasks = approxGb >= 32
        ? I18n::t("Games, creative work, many tabs, virtual machines.")
        : (approxGb >= 16 ? I18n::t("Office work, studying, gaming, and moderate development.")
                          : I18n::t("Light office work. Modern games and Chrome will be limited by the storage capacity."));
    rating.relevance2026 = typeName.contains(QStringLiteral("DDR5")) && approxGb >= 16
        ? I18n::t("DDR5 and sufficient capacity in 2026 are the current standard.")
        : (approxGb < 8 ? I18n::t("In 2026, this amount will seem outdated.")
                        : I18n::t("A viable configuration, but not top of the market."));
    return finish(rating, tier, I18n::t("volume and type from Windows"));
}

ComponentRating HardwareTierAnalyzer::rateStorage(const DiskSnapshot &disk) const
{
    if (disk.model.trimmed().isEmpty() && disk.sizeBytes == 0) {
        return unrated(ComponentKind::Storage,
                       I18n::t("Storage"),
                       I18n::t("The drive is not identified."));
    }

    ComponentRating rating;
    rating.id = QStringLiteral("storage.") + (disk.model.isEmpty() ? QStringLiteral("disk") : disk.model);
    rating.kind = ComponentKind::Storage;
    rating.kindTitle = componentKindTitle(ComponentKind::Storage);
    rating.title = I18n::t("Storage");
    rating.model = disk.model.trimmed().isEmpty() ? I18n::t("Drive without a model") : disk.model.trimmed();
    if (disk.sizeBytes > 0) {
        rating.model += QStringLiteral(" · %1").arg(formatBytes(disk.sizeBytes));
    }
    rating.evidence = I18n::t("Model: %1. Bus: %2. Type: %3")
                          .arg(disk.model.isEmpty() ? I18n::t("no") : disk.model,
                               disk.busType.isEmpty() ? disk.interfaceType : disk.busType,
                               disk.mediaKind.isEmpty() ? I18n::t("unspecified") : disk.mediaKind);
    rating.evidence += I18n::t(". The SMART/HealthStatus is not included in this assessment.");

    const bool nvme = looksNvme(disk);
    const bool ssd = looksSsd(disk);
    const bool hdd = looksHdd(disk);
    const double gb = disk.sizeBytes / 1.0e9;
    int rank = 3;
    if (hdd && !ssd) {
        rank = 6;
    } else if (nvme) {
        if (gb >= 1800) {
            rank = 1;
        } else if (gb >= 450) {
            rank = 2;
        } else {
            rank = 3;
        }
    } else if (ssd) {
        rank = gb >= 450 ? 4 : 5;
    } else if (disk.sizeBytes > 0) {
        rank = 3;
    }

    const MarketTier tier = clampTier(rank);
    rating.explanation = I18n::t("%1 — %2 by type and capacity. Windows often does not report exact Gen4/Gen5 bus speed, so PCIe generation is not invented. Drive wear is assessed separately in diagnostics.")
                             .arg(rating.model, marketTierTitle(tier));
    if (nvme) {
        rating.relativePerformance = I18n::t("NVMe is a current 2026 storage class. MB/s figures are not stated without a test.");
        rating.tasks = I18n::t("System, games, installation. By 2026, NVMe will be the norm.");
        rating.relevance2026 = gb >= 450
            ? I18n::t("The volume and type meet the expectations of the 2026 market.")
            : I18n::t("The type is relevant, but the storage capacity is a bit small for a modern game library.");
    } else if (ssd) {
        rating.relativePerformance = I18n::t("SATA SSDs are noticeably slower than NVMe drives, but faster than HDDs.");
        rating.tasks = I18n::t("System and documents. Difficult game installation – with reservations.");
        rating.relevance2026 = I18n::t("In 2026, a SATA SSD will be a low- to mid-range option for a laptop.");
    } else {
        rating.relativePerformance = I18n::t("The HDD speed does not meet the expectations for 2026.");
        rating.tasks = I18n::t("File archive. The system and games on the HDD will be slow.");
        rating.relevance2026 = I18n::t("As a system drive, it looks outdated in 2026.");
    }
    return finish(rating, tier, I18n::t("type and capacity of the storage device"));
}

ComponentRating HardwareTierAnalyzer::rateDisplay(const DisplaySnapshot &display) const
{
    if (display.width <= 0 || display.height <= 0) {
        return unrated(ComponentKind::Display,
                       I18n::t("Screen"),
                       I18n::t("Display resolution not received. Panel type, brightness, and gamut are not invented."));
    }

    ComponentRating rating;
    rating.id = QStringLiteral("display");
    rating.kind = ComponentKind::Display;
    rating.kindTitle = componentKindTitle(ComponentKind::Display);
    rating.title = I18n::t("Screen");
    rating.model = QStringLiteral("%1 × %2").arg(display.width).arg(display.height);
    if (display.refreshHz > 0) {
        rating.model += I18n::t("%1 Hz").arg(qRound(display.refreshHz));
    }
    rating.evidence = I18n::t("Active Windows display: %1×%2, %3 Hz. Panel type and brightness are unavailable and not filled in.")
                          .arg(display.width)
                          .arg(display.height)
                          .arg(display.refreshHz, 0, 'f', 0);

    const int pixels = display.width * display.height;
    const int hz = qRound(display.refreshHz);
    int rank = 3;
    if (display.width <= 1400 && display.height <= 800) {
        rank = 6;
    } else if (pixels >= 3500000 && hz >= 160) {
        rank = 0;
    } else if (pixels >= 3500000 && hz >= 120) {
        rank = 1;
    } else if (pixels >= 3500000) {
        rank = 1;
    } else if (pixels >= 2000000 && hz >= 240) {
        rank = 1;
    } else if (pixels >= 2000000 && hz >= 144) {
        rank = 2;
    } else if (hz >= 144) {
        rank = 2;
    } else if (pixels >= 2000000) {
        rank = 3;
    } else if (hz >= 90) {
        rank = 3;
    } else {
        rank = 4;
    }

    const MarketTier tier = clampTier(rank);
    rating.explanation = I18n::t("%1 — %2. Rated by resolution and refresh. IPS/OLED, DCI-P3, and nits are shown only with reliable data — none now.")
                             .arg(rating.model, marketTierTitle(tier));
    rating.relativePerformance = hz >= 144
        ? I18n::t("High refresh helps in games. Color accuracy is not claimed without EDID/panel data.")
        : I18n::t("60–90 Hz is a usable screen. For 2026 gaming, high refresh is expected on gaming models.");
    rating.tasks = pixels >= 2000000
        ? I18n::t("Work, watching, gaming. There are enough extra pixels for editing.")
        : I18n::t("Office and web. For gaming, frequency and GPU are more important than Extra HD.");
    rating.relevance2026 = (display.width <= 1400)
        ? I18n::t("HD 1366×768 in 2026 — an outdated class.")
        : I18n::t("Full HD and higher will still be the mainstream standard in 2026.");
    return finish(rating, tier, I18n::t("Windows resolution and refresh rate"));
}

HardwareTierReport HardwareTierAnalyzer::analyze(const HardwareSnapshot &hardware) const
{
    HardwareTierReport report;
    report.catalogDate = m_catalog.asOf();
    report.catalogSource = m_catalog.source();
    report.catalogOrigin = m_catalog.origin();
    report.loadedAt = QDateTime::currentDateTime();
    if (m_catalog.isValid() && m_catalog.asOf().isValid()) {
        const int age = m_catalog.asOf().daysTo(QDate::currentDate());
        if (age > m_catalog.staleAfterDays()) {
            report.catalogStale = true;
            report.staleWarning = I18n::t("Catalog currency from %1. Data older than %2 days may not reflect today's market.")
                                      .arg(m_catalog.asOf().toString(QStringLiteral("dd.MM.yyyy")))
                                      .arg(m_catalog.staleAfterDays());
        }
    } else {
        report.catalogStale = true;
        report.staleWarning = I18n::t("Component catalog not loaded. Only built-in generation heuristics are used.");
    }

    if (!hardware.cpuName.trimmed().isEmpty() || hardware.cpuCores > 0) {
        const ComponentRating cpu = rateCpu(hardware.cpuName, hardware.cpuCores, hardware.cpuLogicalProcessors);
        if (cpu.identified) {
            report.ratings << cpu;
        }
    }

    bool discreteGpu = false;
    for (const GpuAdapterSnapshot &gpu : hardware.gpus) {
        if (looksSoftwareGpu(gpu)) {
            continue;
        }
        ComponentRating rated = rateGpu(gpu);
        if (!rated.identified) {
            continue;
        }
        const QString norm = normalizeName(gpu.name);
        if (norm.contains(QStringLiteral("rtx")) || norm.contains(QStringLiteral("gtx"))
            || norm.contains(QStringLiteral("rx ")) || norm.contains(QStringLiteral("arc "))) {
            discreteGpu = true;
            rated.title = I18n::t("Discrete GPU");
        } else {
            rated.title = discreteGpu ? I18n::t("Integrated GPU") : I18n::t("GPU");
        }
        report.ratings << rated;
    }
    if (hardware.gpus.isEmpty() && !hardware.gpuName.trimmed().isEmpty()) {
        GpuAdapterSnapshot fallback;
        fallback.name = hardware.gpuName;
        fallback.dedicatedVideoMemory = hardware.gpuMemoryBytes;
        const ComponentRating rated = rateGpu(fallback);
        if (rated.identified) {
            report.ratings << rated;
        }
    }

    if (hardware.ramBytes > 0 || !hardware.memoryModules.isEmpty()) {
        quint32 ramSpeed = 0;
        for (const MemoryModuleSnapshot &module : hardware.memoryModules) {
            ramSpeed = qMax(ramSpeed, module.speedMHz);
        }
        const ComponentRating ram = rateRam(hardware.ramBytes, hardware.ramType, ramSpeed);
        if (ram.identified) {
            report.ratings << ram;
        }
    }

    for (const DiskSnapshot &disk : hardware.disks) {
        const ComponentRating storage = rateStorage(disk);
        if (storage.identified) {
            report.ratings << storage;
        }
    }

    int index = 1;
    for (const DisplaySnapshot &display : hardware.displays) {
        ComponentRating rated = rateDisplay(display);
        if (!rated.identified) {
            continue;
        }
        rated.id = QStringLiteral("display.%1").arg(index);
        if (hardware.displays.size() > 1) {
            rated.title = I18n::t("Display %1", QString::number(index));
        }
        report.ratings << rated;
        ++index;
    }

    return report;
}

} // namespace lc
