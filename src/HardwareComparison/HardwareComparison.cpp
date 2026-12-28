#include "HardwareComparison/HardwareComparison.h"
#include "HardwareTier/HardwareTier.h"

#include <QPair>
#include <QRegularExpression>
#include <QtMath>
#include "i18n/I18n.h"

namespace lc {
namespace {

QString collapse(QString value)
{
    value = value.toLower().trimmed();
    value.replace(QStringLiteral("(r)"), QString());
    value.replace(QStringLiteral("(tm)"), QString());
    value.replace(QChar(0x00AE), QChar());
    value.replace(QChar(0x2122), QChar());
    value.replace(QLatin1Char('-'), QLatin1Char(' '));
    value.replace(QLatin1Char('_'), QLatin1Char(' '));
    value.replace(QLatin1Char(','), QLatin1Char(' '));
    value.replace(QStringLiteral("×"), QStringLiteral("x"));
    value.replace(QStringLiteral("  "), QStringLiteral(" "));
    while (value.contains(QStringLiteral("  "))) {
        value.replace(QStringLiteral("  "), QStringLiteral(" "));
    }
    return value.trimmed();
}

QString vendorAlias(QString value)
{
    const QString raw = value.toLower();
    value = collapse(value);
    if (raw.contains(QStringLiteral("micro-star")) || value.contains(QStringLiteral("micro star"))
        || value == QStringLiteral("msi") || value.contains(QStringLiteral(" msi"))) {
        return QStringLiteral("msi");
    }
    if (value.contains(QStringLiteral("hewlett")) || value == QStringLiteral("hp")
        || raw.contains(QStringLiteral("hewlett-packard"))) {
        return QStringLiteral("hp");
    }
    if (value.contains(QStringLiteral("lenovo")) || value.contains(QStringLiteral("thinkpad"))) {
        return QStringLiteral("lenovo");
    }
    if (value.contains(QStringLiteral("asus")) || value.contains(QStringLiteral("asustek"))) {
        return QStringLiteral("asus");
    }
    if (value.contains(QStringLiteral("acer"))) {
        return QStringLiteral("acer");
    }
    if (value.contains(QStringLiteral("dell"))) {
        return QStringLiteral("dell");
    }
    if (value.contains(QStringLiteral("huawei")) || value.contains(QStringLiteral("honor"))) {
        return QStringLiteral("huawei");
    }
    if (value.contains(QStringLiteral("gigabyte")) || value.contains(QStringLiteral("aorus"))) {
        return QStringLiteral("gigabyte");
    }
    if (value.contains(QStringLiteral("microsoft")) || value.contains(QStringLiteral("surface"))) {
        return QStringLiteral("microsoft");
    }
    if (value.contains(QStringLiteral("samsung"))) {
        return QStringLiteral("samsung");
    }
    if (value.contains(QStringLiteral("apple"))) {
        return QStringLiteral("apple");
    }
    return value;
}

bool fuzzyContains(const QString &a, const QString &b)
{
    if (a.isEmpty() || b.isEmpty()) {
        return false;
    }
    return a.contains(b) || b.contains(a);
}

std::optional<double> parseNumber(const QString &text)
{
    const QRegularExpression rx(QStringLiteral("(\\d+[\\.,]?\\d*)"));
    const auto match = rx.match(text);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    QString raw = match.captured(1);
    raw.replace(QLatin1Char(','), QLatin1Char('.'));
    bool ok = false;
    const double value = raw.toDouble(&ok);
    if (!ok) {
        return std::nullopt;
    }
    return value;
}

enum class CapacityKind { Bytes, WattHours, Unknown };

struct ParsedCapacity {
    double value = 0;
    CapacityKind kind = CapacityKind::Unknown;
};

ParsedCapacity parseCapacity(const QString &text)
{
    ParsedCapacity result;
    const std::optional<double> number = parseNumber(text);
    if (!number) {
        return result;
    }
    const QString lower = collapse(text);
    result.value = *number;
    if (lower.contains(QStringLiteral("тб")) || lower.contains(QStringLiteral("tb"))) {
        result.kind = CapacityKind::Bytes;
        result.value *= 1000.0 * 1000.0 * 1000.0 * 1000.0;
    } else if (lower.contains(QStringLiteral("гб")) || lower.contains(QStringLiteral("gb"))
               || lower.contains(QStringLiteral("gib"))) {
        result.kind = CapacityKind::Bytes;
        result.value *= 1000.0 * 1000.0 * 1000.0;
    } else if (lower.contains(QStringLiteral("мб")) || lower.contains(QStringLiteral("mb"))) {
        result.kind = CapacityKind::Bytes;
        result.value *= 1000.0 * 1000.0;
    } else if (lower.contains(QStringLiteral("мвт")) || lower.contains(QStringLiteral("mwh"))) {
        result.kind = CapacityKind::WattHours;
        result.value /= 1000.0;
    } else if (lower.contains(QStringLiteral("вт")) || lower.contains(QStringLiteral("wh"))) {
        result.kind = CapacityKind::WattHours;
    } else if (*number >= 8 && *number <= 256) {
        result.kind = CapacityKind::Bytes;
        result.value *= 1000.0 * 1000.0 * 1000.0;
    } else if (*number >= 20 && *number <= 200) {
        result.kind = CapacityKind::WattHours;
    }
    return result;
}

QString extractCpuKey(const QString &text)
{
    return HardwareTierAnalyzer::cpuIdentityKey(text);
}

QString extractGpuKey(const QString &text)
{
    return HardwareTierAnalyzer::gpuIdentityKey(text);
}

bool numberedGpuKey(const QString &key)
{
    return key.contains(QStringLiteral("rtx ")) || key.contains(QStringLiteral("gtx "))
        || key.startsWith(QStringLiteral("rx ")) || key.contains(QStringLiteral("arc "));
}

QPair<int, int> parseResolution(const QString &text)
{
    const QRegularExpression rx(QStringLiteral("(\\d{3,5})\\s*[xх×]\\s*(\\d{3,5})"));
    const auto match = rx.match(collapse(text).replace(QStringLiteral("х"), QStringLiteral("x")));
    if (!match.hasMatch()) {
        return {0, 0};
    }
    return {match.captured(1).toInt(), match.captured(2).toInt()};
}

bool bytesLookEqual(double claimedBytes, quint64 actualBytes)
{
    if (claimedBytes <= 0 || actualBytes == 0) {
        return false;
    }
    const double actual = static_cast<double>(actualBytes);
    const double ratio = actual / claimedBytes;
    if (ratio >= 0.88 && ratio <= 1.12) {
        return true;
    }
    const double claimedGiB = claimedBytes / (1024.0 * 1024.0 * 1024.0);
    const double actualGiB = actual / (1024.0 * 1024.0 * 1024.0);
    const double claimedGB = claimedBytes / 1.0e9;
    const double actualGB = actual / 1.0e9;
    // 32 GB decimal vs 31.8 GiB, 512 GB vs 476 GiB — это единицы, а не другая комплектация.
    if (qAbs(qRound(actualGiB) - qRound(claimedGiB)) <= 1) {
        return true;
    }
    if (qAbs(qRound(actualGB) - qRound(claimedGB)) <= 1) {
        return true;
    }
    if (qAbs(actualGB - claimedGB) / claimedGB <= 0.12) {
        return true;
    }
    const double binaryFromDecimal = claimedBytes * (1000.0 / 1024.0) * (1000.0 / 1024.0) * (1000.0 / 1024.0);
    if (qAbs(actual - binaryFromDecimal) / qMax(actual, binaryFromDecimal) <= 0.08) {
        return true;
    }
    return false;
}

ComparisonItem makeItem(const QString &field,
                        const QString &claimed,
                        const QString &detected,
                        ComparisonOutcome outcome,
                        const QString &difference,
                        const QString &why,
                        const QString &advice)
{
    ComparisonItem item;
    item.field = field;
    item.claimed = claimed;
    item.detected = detected;
    item.outcome = outcome;
    item.difference = difference;
    item.whyImportant = why;
    item.recommendation = advice;
    return item;
}

} // namespace

ComparisonReport HardwareComparison::compare(const ClaimedSpecs &claimed,
                                             const HardwareSnapshot &hardware) const
{
    ComparisonReport report;

    auto add = [&](ComparisonItem item) {
        if (item.outcome == ComparisonOutcome::Mismatch) {
            report.hasMismatch = true;
        }
        report.items << item;
    };

    if (!claimed.manufacturer.trimmed().isEmpty()) {
        if (hardware.manufacturer.trimmed().isEmpty()) {
            add(makeItem(I18n::t("Manufacturer"),
                         claimed.manufacturer,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("Windows did not return the manufacturer."),
                         I18n::t("Without the manufacturer, it is more difficult to check whether the device matches the listing."),
                         I18n::t("Check the sticker on the housing.")));
        } else if (vendorAlias(claimed.manufacturer) == vendorAlias(hardware.manufacturer)
                   || fuzzyContains(collapse(claimed.manufacturer), collapse(hardware.manufacturer))) {
            add(makeItem(I18n::t("Manufacturer"),
                         claimed.manufacturer,
                         hardware.manufacturer,
                         ComparisonOutcome::Match,
                         {},
                         {},
                         {}));
        } else {
            add(makeItem(I18n::t("Manufacturer"),
                         claimed.manufacturer,
                         hardware.manufacturer,
                         ComparisonOutcome::Mismatch,
                         I18n::t("The declared brand does not match the SMBIOS/Windows data."),
                         I18n::t("They may sell a different product line or a refurbished housing."),
                         I18n::t("Stop the purchase until the seller explains the difference.")));
        }
    }

    if (!claimed.model.trimmed().isEmpty()) {
        if (hardware.model.trimmed().isEmpty()) {
            add(makeItem(I18n::t("Model"),
                         claimed.model,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("The system did not report the model."),
                         I18n::t("The model is needed to verify the modification."),
                         I18n::t("Check the sticker and BIOS.")));
        } else if (fuzzyContains(collapse(claimed.model), collapse(hardware.model))) {
            add(makeItem(I18n::t("Model"), claimed.model, hardware.model, ComparisonOutcome::Match, {}, {}, {}));
        } else {
            add(makeItem(I18n::t("Model"),
                         claimed.model,
                         hardware.model,
                         ComparisonOutcome::Mismatch,
                         I18n::t("The model line in the system is different."),
                         I18n::t("Often, it is a different version with a different screen, GPU, or battery."),
                         I18n::t("Check the full model code against the listing and the sticker.")));
        }
    }

    if (!claimed.cpu.trimmed().isEmpty()) {
        if (hardware.cpuName.trimmed().isEmpty()) {
            add(makeItem(I18n::t("CPU"),
                         claimed.cpu,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("CPU model not received."),
                         I18n::t("The processor is a key part of the configuration."),
                         I18n::t("Repeat the scan or check the BIOS.")));
        } else {
            const QString claimedKey = extractCpuKey(claimed.cpu);
            const QString detectedKey = extractCpuKey(hardware.cpuName);
            if (claimedKey == detectedKey || fuzzyContains(claimedKey, detectedKey)) {
                add(makeItem(I18n::t("CPU"), claimed.cpu, hardware.cpuName, ComparisonOutcome::Match, {}, {}, {}));
            } else {
                add(makeItem(I18n::t("CPU"),
                             claimed.cpu,
                             hardware.cpuName,
                             ComparisonOutcome::Mismatch,
                             I18n::t("The processor model code is different."),
                             I18n::t("A different CPU changes performance, thermal design power (TDP), and price."),
                             I18n::t("Do not buy until the seller confirms the actual processor.")));
            }
        }
    }

    if (!claimed.gpu.trimmed().isEmpty()) {
        QStringList gpuNames;
        for (const GpuAdapterSnapshot &gpu : hardware.gpus) {
            if (!gpu.software) {
                gpuNames << gpu.name;
            }
        }
        if (gpuNames.isEmpty() && !hardware.gpuName.isEmpty()) {
            gpuNames << hardware.gpuName;
        }
        if (gpuNames.isEmpty()) {
            add(makeItem(I18n::t("GPU"),
                         claimed.gpu,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("Adapter not found via DXGI/WMI."),
                         I18n::t("A discrete graphics card often accounts for a large part of the price."),
                         I18n::t("Check whether the discrete graphics are enabled in the BIOS.")));
        } else {
            bool matched = false;
            const QString claimedKey = extractGpuKey(claimed.gpu);
            QString detectedJoin = gpuNames.join(QStringLiteral(", "));
            for (const QString &name : gpuNames) {
                const QString detectedKey = extractGpuKey(name);
                if (numberedGpuKey(claimedKey) || numberedGpuKey(detectedKey)) {
                    if (claimedKey == detectedKey) {
                        matched = true;
                        break;
                    }
                } else if (claimedKey == detectedKey
                           || fuzzyContains(collapse(claimed.gpu), collapse(name))) {
                    matched = true;
                    break;
                }
            }
            if (matched) {
                add(makeItem(I18n::t("GPU"), claimed.gpu, detectedJoin, ComparisonOutcome::Match, {}, {}, {}));
            } else {
                add(makeItem(I18n::t("GPU"),
                             claimed.gpu,
                             detectedJoin,
                             ComparisonOutcome::Mismatch,
                             I18n::t("The detected GPU does not match the declared model."),
                             I18n::t("A gap such as RTX 4060 instead of 4070 strongly affects price and performance."),
                             I18n::t("Check the ad and ask for an explanation.")));
            }
        }
    }

    if (!claimed.ram.trimmed().isEmpty()) {
        const ParsedCapacity parsed = parseCapacity(claimed.ram);
        if (hardware.ramBytes == 0) {
            add(makeItem(I18n::t("RAM"),
                         claimed.ram,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("RAM size not received."),
                         I18n::t("The memory capacity needs to be checked against the listing."),
                         I18n::t("Repeat the scan.")));
        } else if (parsed.kind != CapacityKind::Bytes) {
            add(makeItem(I18n::t("RAM"),
                         claimed.ram,
                         formatBytes(hardware.ramBytes),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("The declared volume could not be understood."),
                         I18n::t("Specify the capacity as 16 GB or 32 GB."),
                         I18n::t("Correct the description and repeat the comparison.")));
        } else if (bytesLookEqual(parsed.value, hardware.ramBytes)) {
            add(makeItem(I18n::t("RAM"),
                         claimed.ram,
                         formatBytes(hardware.ramBytes),
                         ComparisonOutcome::Match,
                         I18n::t("GiB/GB and a possible reserve for graphics have been taken into account."),
                         {},
                         {}));
        } else {
            add(makeItem(I18n::t("RAM"),
                         claimed.ram,
                         formatBytes(hardware.ramBytes),
                         ComparisonOutcome::Mismatch,
                         I18n::t("The actual volume differs significantly from the stated one."),
                         I18n::t("Less memory reduces the space available for apps and games."),
                         I18n::t("Ask the seller to confirm specs; do not rely on the listing alone.")));
        }
    }

    if (!claimed.ramType.trimmed().isEmpty()) {
        if (hardware.ramType.trimmed().isEmpty()) {
            add(makeItem(I18n::t("Memory type"),
                         claimed.ramType,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("SMBIOS did not report the type of modules."),
                         I18n::t("DDR4 and DDR5 cannot be interchanged."),
                         I18n::t("Check the markings on the slats, if the casing allows.")));
        } else if (HardwareTierAnalyzer::ramTypeKey(claimed.ramType)
                   == HardwareTierAnalyzer::ramTypeKey(hardware.ramType)) {
            add(makeItem(I18n::t("Memory type"), claimed.ramType, hardware.ramType, ComparisonOutcome::Match, {}, {}, {}));
        } else {
            add(makeItem(I18n::t("Memory type"),
                         claimed.ramType,
                         hardware.ramType,
                         ComparisonOutcome::Mismatch,
                         I18n::t("The type of modules is different."),
                         I18n::t("This is a different platform or an incorrect ad."),
                         I18n::t("Check the type of memory before purchasing.")));
        }
    }

    if (!claimed.storage.trimmed().isEmpty()) {
        if (hardware.disks.isEmpty()) {
            add(makeItem(I18n::t("Storage"),
                         claimed.storage,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("Windows did not return the list of disks."),
                         I18n::t("The volume and model of the hard drive are often misrepresented in ads."),
                         I18n::t("Repeat the scan.")));
        } else {
            QStringList detected;
            bool sizeMatch = false;
            bool modelMatch = false;
            const ParsedCapacity parsed = parseCapacity(claimed.storage);
            const QString claimedNorm = collapse(claimed.storage);
            for (const DiskSnapshot &disk : hardware.disks) {
                detected << QStringLiteral("%1 (%2)").arg(disk.model, formatBytes(disk.sizeBytes));
                if (parsed.kind == CapacityKind::Bytes && bytesLookEqual(parsed.value, disk.sizeBytes)) {
                    sizeMatch = true;
                }
                if (!disk.model.isEmpty() && fuzzyContains(claimedNorm, collapse(disk.model))) {
                    modelMatch = true;
                }
            }
            const bool hasModelHint = claimedNorm.contains(QRegularExpression(QStringLiteral("[a-z]{3,}")));
            if ((parsed.kind != CapacityKind::Bytes || sizeMatch)
                && (!hasModelHint || modelMatch || parsed.kind == CapacityKind::Bytes)) {
                if (parsed.kind == CapacityKind::Bytes && sizeMatch && !hasModelHint) {
                    add(makeItem(I18n::t("Storage"),
                                 claimed.storage,
                                 detected.join(QStringLiteral("; ")),
                                 ComparisonOutcome::Match,
                                 I18n::t("The difference between decimal TB and Windows gibibytes has been taken into account."),
                                 {},
                                 {}));
                } else if (modelMatch || sizeMatch) {
                    add(makeItem(I18n::t("Storage"),
                                 claimed.storage,
                                 detected.join(QStringLiteral("; ")),
                                 ComparisonOutcome::Match,
                                 {},
                                 {},
                                 {}));
                } else {
                    add(makeItem(I18n::t("Storage"),
                                 claimed.storage,
                                 detected.join(QStringLiteral("; ")),
                                 ComparisonOutcome::CouldNotVerify,
                                 I18n::t("There are not enough matches to confirm the model."),
                                 I18n::t("The drive is easy to replace."),
                                 I18n::t("Check the model in the drive properties.")));
                }
            } else {
                add(makeItem(I18n::t("Storage"),
                             claimed.storage,
                             detected.join(QStringLiteral("; ")),
                             ComparisonOutcome::Mismatch,
                             I18n::t("The model or capacity of the drive does not match what is stated."),
                             I18n::t("A smaller or different disc changes the available space and lifespan."),
                             I18n::t("Ask for an explanation of the configuration before payment.")));
            }
        }
    }

    if (!claimed.displayResolution.trimmed().isEmpty()) {
        if (hardware.displays.isEmpty()) {
            add(makeItem(I18n::t("Display resolution"),
                         claimed.displayResolution,
                         I18n::t("unspecified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("Screen parameters not received."),
                         I18n::t("Resolution affects the sharpness and price of the sensor."),
                         I18n::t("Check the Windows display settings.")));
        } else {
            const auto claimedRes = parseResolution(claimed.displayResolution);
            bool matched = false;
            QStringList detected;
            for (const DisplaySnapshot &display : hardware.displays) {
                detected << QStringLiteral("%1 × %2").arg(display.width).arg(display.height);
                if (claimedRes.first > 0
                    && ((claimedRes.first == display.width && claimedRes.second == display.height)
                        || (claimedRes.first == display.height && claimedRes.second == display.width))) {
                    matched = true;
                }
            }
            if (claimedRes.first == 0) {
                add(makeItem(I18n::t("Display resolution"),
                             claimed.displayResolution,
                             detected.join(QStringLiteral("; ")),
                             ComparisonOutcome::CouldNotVerify,
                             I18n::t("Failed to parse the claimed resolution."),
                             I18n::t("Specify it as 1920x1080 or 2560x1600."),
                             I18n::t("Correct the field and scan again.")));
            } else if (matched) {
                add(makeItem(I18n::t("Display resolution"),
                             claimed.displayResolution,
                             detected.join(QStringLiteral("; ")),
                             ComparisonOutcome::Match,
                             {},
                             {},
                             {}));
            } else {
                add(makeItem(I18n::t("Display resolution"),
                             claimed.displayResolution,
                             detected.join(QStringLiteral("; ")),
                             ComparisonOutcome::Mismatch,
                             I18n::t("The current video mode does not match the one specified."),
                             I18n::t("There may be a different sensor or a lower resolution."),
                             I18n::t("Check the scale settings and the native resolution.")));
            }
        }
    }

    if (!claimed.refreshRate.trimmed().isEmpty()) {
        const std::optional<double> claimedHz = parseNumber(claimed.refreshRate);
        if (hardware.displays.isEmpty() || !claimedHz) {
            add(makeItem(I18n::t("Refresh Rate"),
                         claimed.refreshRate,
                         hardware.displays.isEmpty() ? I18n::t("not specified")
                                                     : QString::number(hardware.displays.first().refreshHz, 'f', 0)
                                                           + I18n::t("[Hz]"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("Insufficient data to compare frequencies."),
                         I18n::t("Gaming panels often claim 144/165 Hz."),
                         I18n::t("Specify the frequency as a number, for example, 144.")));
        } else {
            bool matched = false;
            QStringList detected;
            for (const DisplaySnapshot &display : hardware.displays) {
                detected << I18n::t("%1 Hz").arg(display.refreshHz, 0, 'f', 0);
                if (qAbs(display.refreshHz - *claimedHz) <= 2.0
                    || (qAbs(display.refreshHz - 59.94) <= 1.0 && qAbs(*claimedHz - 60.0) <= 1.0)) {
                    matched = true;
                }
            }
            if (matched) {
                add(makeItem(I18n::t("Refresh Rate"),
                             claimed.refreshRate,
                             detected.join(QStringLiteral("; ")),
                             ComparisonOutcome::Match,
                             {},
                             {},
                             {}));
            } else {
                add(makeItem(I18n::t("Refresh Rate"),
                             claimed.refreshRate,
                             detected.join(QStringLiteral("; ")),
                             ComparisonOutcome::Mismatch,
                             I18n::t("The current frequency differs from the stated one."),
                             I18n::t("Sometimes 60 Hz mode is enabled on a 144 Hz panel — that is not always a different display."),
                             I18n::t("Check the refresh rate in the Windows display settings.")));
            }
        }
    }

    if (!claimed.batteryCapacity.trimmed().isEmpty()) {
        const ParsedCapacity parsed = parseCapacity(claimed.batteryCapacity);
        if (!hardware.battery.designCapacityMWh.has_value()) {
            add(makeItem(I18n::t("Battery capacity"),
                         claimed.batteryCapacity,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("Design Capacity is not available."),
                         I18n::t("Battery capacity cannot be made up."),
                         I18n::t("Run powercfg /batteryreport.")));
        } else if (parsed.kind != CapacityKind::WattHours && parsed.kind != CapacityKind::Unknown) {
            add(makeItem(I18n::t("Battery capacity"),
                         claimed.batteryCapacity,
                         I18n::t("%1 MWh").arg(*hardware.battery.designCapacityMWh),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("Unable to understand the stated capacity."),
                         I18n::t("Specify Wh or MWh."),
                         I18n::t("Correct the field in the description.")));
        } else {
            const double detectedWh = *hardware.battery.designCapacityMWh / 1000.0;
            const std::optional<double> claimedNumber = parseNumber(claimed.batteryCapacity);
            const double claimedWh = parsed.kind == CapacityKind::WattHours
                ? parsed.value
                : claimedNumber.value_or(0);
            if (claimedWh > 0 && qAbs(detectedWh - claimedWh) / claimedWh <= 0.12) {
                add(makeItem(I18n::t("Battery capacity"),
                             claimed.batteryCapacity,
                             I18n::t("%1 Wh (design)").arg(detectedWh, 0, 'f', 1),
                             ComparisonOutcome::Match,
                             {},
                             {},
                             {}));
            } else {
                add(makeItem(I18n::t("Battery capacity"),
                             claimed.batteryCapacity,
                             I18n::t("%1 Wh (design)").arg(detectedWh, 0, 'f', 1),
                             ComparisonOutcome::Mismatch,
                             I18n::t("The factory capacity does not match the stated one."),
                             I18n::t("They could have installed a different battery or overstated the battery life."),
                             I18n::t("Check the battery report against the listing.")));
            }
        }
    }

    if (!claimed.os.trimmed().isEmpty()) {
        if (hardware.osName.trimmed().isEmpty()) {
            add(makeItem(I18n::t("Operating System"),
                         claimed.os,
                         I18n::t("not specified"),
                         ComparisonOutcome::CouldNotVerify,
                         I18n::t("The system name has not been received."),
                         {},
                         {}));
        } else {
            const QString claimedOs = collapse(claimed.os);
            const QString detectedOs = collapse(hardware.osName);
            const bool claimed11 = claimedOs.contains(QStringLiteral("11"));
            const bool claimed10 = claimedOs.contains(QStringLiteral("10")) && !claimed11;
            const bool detected11 = detectedOs.contains(QStringLiteral("11"));
            const bool detected10 = detectedOs.contains(QStringLiteral("10")) && !detected11;
            if (fuzzyContains(claimedOs, detectedOs)
                || (claimed11 && detected11)
                || (claimed10 && detected10)) {
                add(makeItem(I18n::t("Operating System"), claimed.os, hardware.osName, ComparisonOutcome::Match, {}, {}, {}));
            } else {
                add(makeItem(I18n::t("Operating System"),
                             claimed.os,
                             hardware.osName,
                             ComparisonOutcome::Mismatch,
                             I18n::t("The installed system does not match the one specified."),
                             I18n::t("A different OS is not a hardware fault, but it may differ from the listing and license."),
                             I18n::t("Check the licence and version with the seller.")));
            }
        }
    }

    return report;
}

} // namespace lc
