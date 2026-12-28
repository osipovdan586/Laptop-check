#include "GpuDiagnostics/GpuDiagnostics.h"
#include "HardwareInfo/HardwareInfo.h"

#include "i18n/I18n.h"

namespace lc {

DiagnosticGuide GpuDiagnostics::guide() const
{
    DiagnosticGuide guide;
    guide.whatTitle = I18n::t("Graphics card");
    guide.whatBody = I18n::t(
        "The GPU displays the image and accelerates graphics. A laptop may have integrated graphics, a discrete GPU, or both.");
    guide.whyBody = I18n::t(
        "Compare the model with the listing and confirm Windows does not consider the adapter faulty. "
        "Video memory size comes from DXGI because WMI AdapterRAM often truncates values above 4 GB.");
    guide.howSteps = {
        I18n::t("Collect the adapter list automatically."),
        I18n::t("Compare names with the listing."),
        I18n::t("For integrated graphics dedicated memory may be 0 — that is normal; check shared memory."),
        I18n::t("No graphics load test is run.")
    };
    guide.criteria = {
        {I18n::t("Adapter present, Status OK, error code 0"), I18n::t("Windows considers the device working."), HealthStatus::Good},
        {I18n::t("Adapter found, status unknown"), I18n::t("Identified without device state."), HealthStatus::InsufficientData},
        {I18n::t("Status Error or ConfigManagerErrorCode ≠ 0"), I18n::t("Driver or device problem."), HealthStatus::Problem}
    };
    guide.criteriaNote = I18n::t(
        "DXGI DedicatedVideoMemory is the adapter's dedicated memory. "
        "Zero dedicated on iGPU is not a fault.");
    guide.limitations = I18n::t("Artifacts, driver crashes, and temperatures are not checked automatically here.");
    guide.autoCollectHint = I18n::t("DXGI adapters, driver, and Win32_VideoController status will be read.");
    guide.manualHint = I18n::t("Note artifacts or a black screen if you see them.");
    return guide;
}

DiagnosticSnapshot GpuDiagnostics::collectAutomatic()
{
    return collectFromHardware(HardwareInfo().collectSystem());
}

DiagnosticSnapshot GpuDiagnostics::collectFromHardware(const HardwareSnapshot &hardware)
{
    DiagnosticSnapshot snapshot;
    snapshot.automaticAttempted = true;
    snapshot.mode = CollectionMode::Automatic;

    QVector<GpuAdapterSnapshot> adapters = hardware.gpus;
    if (adapters.isEmpty() && !hardware.gpuName.isEmpty()) {
        GpuAdapterSnapshot fallback;
        fallback.name = hardware.gpuName;
        fallback.driver = hardware.gpuDriver;
        fallback.dedicatedVideoMemory = hardware.gpuMemoryBytes;
        adapters.push_back(fallback);
    }

    if (adapters.isEmpty()) {
        snapshot.metrics << missingMetric(QStringLiteral("name"), I18n::t("Video adapter"), I18n::t("Could not determine"));
        snapshot.automaticSucceeded = false;
        snapshot.automaticMessage = I18n::t("Video adapter not found.");
        return snapshot;
    }

    snapshot.automaticSucceeded = true;
    snapshot.metrics << metric(QStringLiteral("count"),
                               I18n::t("Adapters found"),
                               QString::number(adapters.size()));

    int index = 1;
    bool anyError = false;
    bool anyOk = false;
    bool anyStatus = false;
    for (const GpuAdapterSnapshot &gpu : adapters) {
        const QString prefix = QStringLiteral("gpu%1").arg(index);
        snapshot.metrics << metric(prefix + QStringLiteral(".name"),
                                   I18n::t("GPU %1", QString::number(index)),
                                   gpu.name);
        if (!gpu.vendor.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".vendor"),
                                       I18n::t("GPU %1: vendor", QString::number(index)),
                                       gpu.vendor);
        }
        if (!gpu.driver.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".driver"),
                                       I18n::t("GPU %1: driver", QString::number(index)),
                                       gpu.driver);
        }
        if (!gpu.driverDate.isEmpty()) {
            snapshot.metrics << metric(prefix + QStringLiteral(".driverDate"),
                                       I18n::t("GPU %1: driver date", QString::number(index)),
                                       gpu.driverDate);
        }
        if (gpu.fromDxgi) {
            snapshot.metrics << metric(prefix + QStringLiteral(".vram"),
                                       I18n::t("GPU %1: DXGI dedicated memory", QString::number(index)),
                                       formatBytes(gpu.dedicatedVideoMemory),
                                       {},
                                       QStringLiteral("DXGI DXGI_ADAPTER_DESC.DedicatedVideoMemory"));
            snapshot.metrics << metric(prefix + QStringLiteral(".shared"),
                                       I18n::t("GPU %1: shared memory", QString::number(index)),
                                       formatBytes(gpu.sharedSystemMemory),
                                       {},
                                       QStringLiteral("DXGI DXGI_ADAPTER_DESC.SharedSystemMemory"));
        } else if (gpu.dedicatedVideoMemory > 0) {
            snapshot.metrics << metric(prefix + QStringLiteral(".vram"),
                                       I18n::t("GPU %1: memory (WMI)", QString::number(index)),
                                       formatBytes(gpu.dedicatedVideoMemory),
                                       {},
                                       QStringLiteral("Win32_VideoController.AdapterRAM (often truncated at 4 GB)"));
        }
        if (!gpu.status.isEmpty()) {
            anyStatus = true;
            if (gpu.status.compare(QStringLiteral("OK"), Qt::CaseInsensitive) == 0) {
                anyOk = true;
            }
            if (gpu.status.contains(QStringLiteral("Error"), Qt::CaseInsensitive)
                || gpu.status.contains(QStringLiteral("Degraded"), Qt::CaseInsensitive)) {
                anyError = true;
            }
            snapshot.metrics << metric(prefix + QStringLiteral(".status"),
                                       I18n::t("GPU %1: Windows status", QString::number(index)),
                                       gpu.status,
                                       {},
                                       QStringLiteral("Win32_VideoController.Status"));
        }
        if (gpu.configErrorCode.has_value()) {
            if (*gpu.configErrorCode != 0) {
                anyError = true;
            }
            snapshot.metrics << metric(prefix + QStringLiteral(".config"),
                                       I18n::t("GPU %1: device code", QString::number(index)),
                                       QString::number(*gpu.configErrorCode));
        }
        ++index;
    }

    const QString yes = I18n::t("yes");
    const QString no = I18n::t("no");
    snapshot.metrics << metric(QStringLiteral("anyError"), I18n::t("Device error"), anyError ? yes : no);
    snapshot.metrics << metric(QStringLiteral("anyOk"), QStringLiteral("Status OK"), anyOk ? yes : no);
    snapshot.metrics << metric(QStringLiteral("anyStatus"), I18n::t("Status received"), anyStatus ? yes : no);
    snapshot.automaticMessage = I18n::t("Video adapters were read via DXGI and WMI. No load test was run.");
    return snapshot;
}

DiagnosticResult GpuDiagnostics::analyze(const DiagnosticSnapshot &snapshot) const
{
    const auto name = findMetric(snapshot, QStringLiteral("gpu1.name"));
    const auto fallback = findMetric(snapshot, QStringLiteral("name"));
    if ((!name || !name->available) && (!fallback || !fallback->available)) {
        return makeResult(HealthStatus::InsufficientData,
                          I18n::t("GPU not identified"),
                          I18n::t("Not enough data even to identify an adapter."),
                          snapshot);
    }

    const QString gpuName = name && name->available ? name->value : fallback->value;
    const auto anyError = findMetric(snapshot, QStringLiteral("anyError"));
    if (anyError && anyError->value == I18n::t("yes")) {
        auto result = makeResult(HealthStatus::Problem,
                                 I18n::t("Windows reports a video adapter error"),
                                 I18n::t("Adapter: %1. Check Device Manager and the driver.", gpuName),
                                 snapshot);
        return result;
    }

    const auto anyOk = findMetric(snapshot, QStringLiteral("anyOk"));
    if (anyOk && anyOk->value == I18n::t("yes")) {
        auto result = makeResult(HealthStatus::Good,
                                 I18n::t("Video adapter appears working"),
                                 I18n::t("Adapter: %1. Windows Status = OK. This is device state, not an artifact check.", gpuName),
                                 snapshot);
        result.recommendations << I18n::t("Compare the GPU model with the listing. If both discrete and integrated GPUs exist, both should appear in the list.");
        return result;
    }

    return makeResult(HealthStatus::InsufficientData,
                      I18n::t("GPU found, device status unknown"),
                      I18n::t("Adapter: %1. Name was read but Windows did not give a clear Status. "
                              "The GPU cannot be declared healthy from the name alone.",
                              gpuName),
                      snapshot);
}

} // namespace lc