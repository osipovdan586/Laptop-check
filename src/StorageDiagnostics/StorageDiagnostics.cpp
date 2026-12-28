#include "StorageDiagnostics/StorageDiagnostics.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

#include <QRegularExpression>

namespace lc {

DiagnosticGuide StorageDiagnostics::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("SSD or HDD drive");
    guide.whatBody = I18n::t(
        "The drive holds Windows, apps, and files. SMART and MSFT_PhysicalDisk health help spot wear early.");
    guide.whyBody = I18n::t(
        "Before buying, know model, capacity, free space, and any disk health warnings.");
    guide.howSteps = {
        I18n::t("Collect the drive list automatically."),
        I18n::t("Compare model, type (SSD/HDD), and capacity with the listing."),
        I18n::t("If Windows returns HealthStatus, Wear, or PredictFailure — the app shows them without invented numbers."),
        I18n::t("USB bridges and RAID often hide SMART — then \"insufficient data\" is honest.")
    };
    guide.criteria = {
        {I18n::t("HealthStatus Healthy and PredictFailure = no"), I18n::t("Windows storage subsystem considers the disk healthy."), HealthStatus::Good},
        {I18n::t("HealthStatus Warning, nonzero problem SMART attributes, high wear"), I18n::t("Deviations present."), HealthStatus::Attention},
        {I18n::t("Unhealthy or PredictFailure = yes"), I18n::t("System warns of failure."), HealthStatus::Problem},
        {I18n::t("Model present, SMART/HealthStatus unavailable"), I18n::t("Insufficient data. Missing SMART is not a fault."), HealthStatus::InsufficientData}
    };
    guide.criteriaNote = I18n::t(
        "Wear on MSFT_PhysicalDisk is consumed-life percent from Windows. "
        "Wear thresholds apply only when that value is actually available.");
    guide.limitations = I18n::t(
        "Not all controllers expose SMART without admin rights. No warning does not prove the disk is new.");
    guide.autoCollectHint = I18n::t("Model, capacity, volumes, media type, and available health metrics will be read.");
    guide.manualHint = I18n::t("Record warnings you saw in another utility.");
    return guide;
}

DiagnosticSnapshot StorageDiagnostics::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot StorageDiagnostics::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;
    const QString yes = I18n::t("yes");
    const QString no = I18n::t("no");

    if (hardware.disks.isEmpty()) {
        snapshot.metrics << missingMetric(QStringLiteral("count"),
                                          I18n::t("Storage drives"),
                                          I18n::t("Windows did not return a disk list"));
        snapshot.automaticSucceeded = false;
        snapshot.automaticMessage = I18n::t("Could not get the drive list.");
        return snapshot;
    }

    snapshot.automaticSucceeded = true;
    snapshot.metrics << metric(QStringLiteral("count"),
                               I18n::t("Drives found"),
                               QString::number(hardware.disks.size()));

    int worstHealth = 0;
    bool anyPredictFailure = false;
    bool predictQueried = false;
    bool anyHealth = false;
    int index = 1;
    for (const DiskSnapshot &disk : hardware.disks) {
        const QString prefix = QStringLiteral("disk%1").arg(index);
        snapshot.metrics << metric(prefix + QStringLiteral(".model"),
                                   I18n::t("Disk %1: model", QString::number(index)),
                                   disk.model.isEmpty() ? I18n::t("Model not specified") : disk.model,
                                   {},
                                   QStringLiteral("Win32_DiskDrive.Model"),
                                   !disk.model.isEmpty());
        if (disk.sizeBytes > 0) {
            snapshot.metrics << metric(prefix + QStringLiteral(".size"),
                                       I18n::t("Disk %1: capacity", QString::number(index)),
                                       formatBytes(disk.sizeBytes),
                                       {},
                                       QStringLiteral("Win32_DiskDrive.Size"));
        }
        if (disk.freeBytes.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".free"),
                                       I18n::t("Disk %1: free", QString::number(index)),
                                       formatBytes(*disk.freeBytes));
        }
        if (!disk.volumeLetters.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".volumes"),
                                       I18n::t("Disk %1: volumes", QString::number(index)),
                                       disk.volumeLetters.join(QStringLiteral(", ")));
        }
        if (!disk.mediaKind.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".kind"),
                                       I18n::t("Disk %1: type", QString::number(index)),
                                       disk.mediaKind);
        }
        if (!disk.busType.isEmpty() || !disk.interfaceType.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".bus"),
                                       I18n::t("Disk %1: bus", QString::number(index)),
                                       disk.busType.isEmpty() ? disk.interfaceType : disk.busType);
        }
        if (disk.storageHealth.has_value() && *disk.storageHealth > 0) {
            anyHealth = true;
            worstHealth = qMax(worstHealth, *disk.storageHealth);
            snapshot.metrics << metric(prefix + QStringLiteral(".health"),
                                       I18n::t("Disk %1: Windows health", QString::number(index)),
                                       disk.healthText,
                                       {},
                                       disk.healthSource.isEmpty()
                                           ? QStringLiteral("MSFT_PhysicalDisk.HealthStatus")
                                           : disk.healthSource);
        } else {
            snapshot.metrics << missingMetric(prefix + QStringLiteral(".health"),
                                              I18n::t("Disk %1: Windows health", QString::number(index)),
                                              disk.healthText.isEmpty()
                                                  ? I18n::t("HealthStatus unknown (0/empty). Get-PhysicalDisk \"Healthy\" is not copied")
                                                  : disk.healthText);
        }
        if (!disk.operationalStatus.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".oper"),
                                       I18n::t("Disk %1: OperationalStatus", QString::number(index)),
                                       disk.operationalStatus,
                                       {},
                                       QStringLiteral("MSFT_PhysicalDisk.OperationalStatus"));
        }
        if (disk.wearPercent.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".wear"),
                                       I18n::t("Disk %1: wear (Wear)", QString::number(index)),
                                       QString::number(*disk.wearPercent),
                                       QStringLiteral("%"));
        }
        if (disk.predictFailure.has_value()) {
            predictQueried = true;
            anyPredictFailure = anyPredictFailure || *disk.predictFailure;
            snapshot.metrics << metric(prefix + QStringLiteral(".predict"),
                                       I18n::t("Disk %1: SMART PredictFailure", QString::number(index)),
                                       *disk.predictFailure ? yes : no,
                                       {},
                                       QStringLiteral("WMI ROOT\\WMI MSStorageDriver_FailurePredictStatus"));
        } else {
            snapshot.metrics << missingMetric(prefix + QStringLiteral(".predict"),
                                              I18n::t("Disk %1: SMART PredictFailure", QString::number(index)),
                                              I18n::t("Unavailable. No response does not mean \"no failure\""));
        }
        if (!disk.smartSource.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".smartSource"),
                                       I18n::t("Disk %1: SMART source", QString::number(index)),
                                       disk.smartSource);
        }
        if (disk.nvmePercentageUsed.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmeUsed"),
                                       I18n::t("Disk %1: NVMe Percentage Used", QString::number(index)),
                                       QString::number(*disk.nvmePercentageUsed),
                                       QStringLiteral("%"),
                                       QStringLiteral("IOCTL NVMe log page 0x02"));
        }
        if (disk.nvmeCriticalWarning.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmeWarn"),
                                       I18n::t("Disk %1: NVMe Critical Warning", QString::number(index)),
                                       QStringLiteral("0x%1").arg(*disk.nvmeCriticalWarning, 2, 16, QLatin1Char('0')),
                                       {},
                                       QStringLiteral("IOCTL NVMe log page 0x02"));
        }
        if (disk.nvmeMediaErrors.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmeMedia"),
                                       I18n::t("Disk %1: NVMe Media Errors", QString::number(index)),
                                       QString::number(*disk.nvmeMediaErrors),
                                       {},
                                       QStringLiteral("NVMe log page 0x02"));
        }
        if (disk.nvmeUnsafeShutdowns.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmeUnsafe"),
                                       I18n::t("Disk %1: NVMe Unsafe Shutdowns", QString::number(index)),
                                       QString::number(*disk.nvmeUnsafeShutdowns),
                                       {},
                                       QStringLiteral("NVMe log page 0x02"));
        }
        if (disk.nvmeAvailableSpare.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmeSpare"),
                                       I18n::t("Disk %1: NVMe Available Spare", QString::number(index)),
                                       QString::number(*disk.nvmeAvailableSpare),
                                       QStringLiteral("%"),
                                       QStringLiteral("NVMe log page 0x02"));
        }
        if (disk.nvmeSpareThreshold.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmeSpareThr"),
                                       I18n::t("Disk %1: NVMe Spare Threshold", QString::number(index)),
                                       QString::number(*disk.nvmeSpareThreshold),
                                       QStringLiteral("%"),
                                       QStringLiteral("IOCTL NVMe log page 0x02"));
        }
        if (disk.nvmeTemperatureC.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmeTemp"),
                                       I18n::t("Disk %1: NVMe temperature", QString::number(index)),
                                       QString::number(*disk.nvmeTemperatureC),
                                       QStringLiteral("°C"),
                                       QStringLiteral("IOCTL NVMe log page 0x02"));
        }
        if (disk.nvmePowerOnHours.has_value()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".nvmePoh"),
                                       I18n::t("Disk %1: NVMe Power On Hours", QString::number(index)),
                                       QString::number(*disk.nvmePowerOnHours),
                                       I18n::t("h"),
                                       QStringLiteral("IOCTL NVMe log page 0x02"));
        }
        for (const QString &note : disk.smartNotes) {
            snapshot.metrics << metric(prefix + QStringLiteral(".smart%1").arg(snapshot.metrics.size()),
                                       I18n::t("Disk %1: SMART", QString::number(index)),
                                       note,
                                       {},
                                       disk.smartSource.isEmpty() ? QStringLiteral("SMART") : disk.smartSource);
        }
        ++index;
    }

    int vol = 1;
    for (const VolumeSnapshot &volume : hardware.volumes) {
        snapshot.metrics << metric(QStringLiteral("vol%1").arg(vol),
                                   I18n::t("Volume %1", volume.letter),
                                   I18n::t("%1 free of %2", formatBytes(volume.freeBytes), formatBytes(volume.sizeBytes)));
        ++vol;
    }

    snapshot.metrics << metric(QStringLiteral("anyHealth"),
                               I18n::t("Windows health rating present"),
                               anyHealth ? yes : no,
                               {},
                               QStringLiteral("MSFT_PhysicalDisk.HealthStatus"));
    snapshot.metrics << metric(QStringLiteral("worstHealth"),
                               I18n::t("Worst HealthStatus"),
                               QString::number(worstHealth),
                               {},
                               QStringLiteral("MSFT_PhysicalDisk.HealthStatus mapped 1=Healthy"));
    if (predictQueried) {
        snapshot.metrics << metric(QStringLiteral("anyPredict"),
                                   QStringLiteral("PredictFailure"),
                                   anyPredictFailure ? yes : no,
                                   {},
                                   QStringLiteral("WMI ROOT\\WMI MSStorageDriver_FailurePredictStatus"));
    } else {
        snapshot.metrics << missingMetric(QStringLiteral("anyPredict"),
                                          QStringLiteral("PredictFailure"),
                                          I18n::t("MSStorageDriver_FailurePredictStatus unavailable; this is not confirmation of health"));
    }

    snapshot.automaticMessage = I18n::t("Drive metrics are from Windows only. Missing SMART fields are not filled in.");
    return snapshot;
}

DiagnosticResult StorageDiagnostics::analyze(const DiagnosticSnapshot &snapshot) const
{
    const QString yes = I18n::t("yes");
    const QString no = I18n::t("no");
    const auto count = findMetric(snapshot, QStringLiteral("count"));
    if (!count || !count->available) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("Storage drives not identified"),
                          I18n::t("Without a disk list you cannot assess configuration and condition."),
                          snapshot);
    }

    const auto predict = findMetric(snapshot, QStringLiteral("anyPredict"));
    if (predict && predict->available && predict->value == yes) {
        auto result = makeResult(HealthStatus::Problem,
                                 I18n::t("SMART warns of failure"),
                                 I18n::t("PredictFailure = yes. The drive cannot be considered healthy."),
                                 snapshot);
        result.recommendations << I18n::t("Do not buy without disk replacement or a large discount.");
        return result;
    }

    const int worst = findMetric(snapshot, QStringLiteral("worstHealth"))
                          ? findMetric(snapshot, QStringLiteral("worstHealth"))->value.toInt()
                          : 0;
    if (worst >= 3) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Windows considers the drive unhealthy"),
                          QStringLiteral("MSFT_PhysicalDisk HealthStatus = Unhealthy."),
                          snapshot);
    }

    bool highWear = false;
    bool warnWear = false;
    bool badSmart = false;
    bool warnSmart = false;
    for (const Metric &item : snapshot.metrics) {
        if (item.key.endsWith(QStringLiteral(".wear")) && item.available) {
            const quint32 wear = item.value.toUInt();
            if (wear >= 90) {
                highWear = true;
            } else if (wear >= 70) {
                warnWear = true;
            }
        }
        if (item.label.contains(QStringLiteral("SMART")) && item.available) {
            const QRegularExpression numberRx(QStringLiteral(": (\\d+)$"));
            const auto match = numberRx.match(item.value);
            if (match.hasMatch()) {
                const qint64 value = match.captured(1).toLongLong();
                if (value > 0 && (item.value.contains(QStringLiteral("197"))
                                  || item.value.contains(QStringLiteral("198"))
                                  || item.value.contains(QStringLiteral("187")))) {
                    badSmart = true;
                } else if (value > 0 && item.value.contains(QStringLiteral("5)"))) {
                    warnSmart = true;
                }
            }
        }
    }

    bool nvmeCritical = false;
    bool nvmeMedia = false;
    for (const Metric &item : snapshot.metrics) {
        if (item.key.endsWith(QStringLiteral(".nvmeWarn")) && item.available
            && item.value != QStringLiteral("0x00")) {
            nvmeCritical = true;
        }
        if (item.key.endsWith(QStringLiteral(".nvmeMedia")) && item.available && item.value.toULongLong() > 0) {
            nvmeMedia = true;
        }
    }

    if (highWear || badSmart || nvmeCritical || nvmeMedia) {
        return makeResult(HealthStatus::Problem,
                          I18n::t("Signs of critical wear or disk errors"),
                          I18n::t("SMART/NVMe/Wear values point to a problem. These are not invented values."),
                          snapshot);
    }
    if (worst == 2 || warnWear || warnSmart) {
        return makeResult(HealthStatus::Attention,
                          I18n::t("Drive needs attention"),
                          I18n::t("Windows or SMART shows a warning or noticeable wear."),
                          snapshot);
    }

    bool nvmePresent = false;
    quint32 nvmeUsed = 0;
    quint64 unsafe = 0;
    quint32 spare = 100;
    for (const Metric &item : snapshot.metrics) {
        if (item.key.endsWith(QStringLiteral(".nvmeUsed")) && item.available) {
            nvmePresent = true;
            nvmeUsed = item.value.toUInt();
        }
        if (item.key.endsWith(QStringLiteral(".nvmeUnsafe")) && item.available) {
            unsafe = item.value.toULongLong();
        }
        if (item.key.endsWith(QStringLiteral(".nvmeSpare")) && item.available) {
            spare = item.value.toUInt();
        }
    }

    const auto anyHealth = findMetric(snapshot, QStringLiteral("anyHealth"));
    const bool healthKnown = anyHealth && anyHealth->value == yes;
    const bool predictKnown = predict && predict->available && predict->value == no;
    if (nvmePresent && !nvmeCritical && !nvmeMedia) {
        if (unsafe >= 200 || nvmeUsed >= 80 || spare < 10) {
            auto result = makeResult(HealthStatus::Attention,
                                     I18n::t("NVMe SMART without failure, but remarks"),
                                     I18n::t("Percentage Used %1%, spare %2%, unsafe shutdowns %3. "
                                             "A modest number of unsafe shutdowns alone is not a fault. "
                                             "PredictFailure unavailable is not proof of health.")
                                         .arg(nvmeUsed)
                                         .arg(spare)
                                         .arg(unsafe),
                                     snapshot);
            return result;
        }
        auto result = makeResult(HealthStatus::Good,
                                 I18n::t("NVMe SMART without critical warnings"),
                                 I18n::t("Log page 0x02: Percentage Used %1%, Available Spare %2%, Critical Warning 0, Media Errors 0. "
                                         "Controller data, not a guarantee of no hidden wear. "
                                         "Missing PredictFailure alone does not confirm health.")
                                     .arg(nvmeUsed)
                                     .arg(spare),
                                 snapshot);
        result.recommendations << I18n::t("Compare model and capacity with the listing.");
        return result;
    }
    if (healthKnown && worst == 1) {
        auto result = makeResult(HealthStatus::Good,
                                 I18n::t("Storage subsystem considers disks healthy"),
                                 I18n::t("Drives found: %1. HealthStatus = Healthy. "
                                         "Windows assessment, not a guarantee of no hidden wear.")
                                     .arg(count->value),
                                 snapshot);
        result.recommendations << I18n::t("Compare model and capacity with the listing.");
        return result;
    }
    if (predictKnown && !healthKnown) {
        auto result = makeResult(HealthStatus::InsufficientData,
                                 I18n::t("No PredictFailure, no full health rating"),
                                 I18n::t("No failure reported, but no full HealthStatus. "
                                         "Not confirmed fault and not proof the disk is new."),
                                 snapshot);
        return result;
    }

    auto result = makeResult(HealthStatus::InsufficientData,
                             I18n::t("Drives identified, health not confirmed"),
                             I18n::t("Drives found: %1. Model and capacity read, but Windows did not return HealthStatus/SMART. "
                                     "Missing SMART due to controller limits is not a fault and not reason for BAD.")
                                 .arg(count->value),
                             snapshot);
    result.recommendations << I18n::t("Ask to show SMART in the vendor utility if the seller agrees.");
    return result;
}

} // namespace lc
