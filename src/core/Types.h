#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <optional>

namespace lc {

enum class HealthStatus {
    Good,
    Attention,
    Problem,
    InsufficientData,
    NotChecked,
    Error,
    ManualCheckRequired
};

enum class OverallVerdict {
    Good,
    Medium,
    Bad
};

enum class ComparisonOutcome {
    Match,
    Mismatch,
    Skipped,
    CouldNotVerify
};

enum class IssueSeverity {
    Info,
    Warning,
    Critical
};

enum class ScoreEvidence {
    Confirmed,
    Suspected,
    NotAFault
};

struct ScoreFactor {
    QString component;
    QString reason;
    int points = 0;
    ScoreEvidence evidence = ScoreEvidence::NotAFault;
    QString influence;
};

enum class CollectionMode {
    Automatic,
    Manual,
    Mixed,
    Interactive
};

enum class CheckKind {
    Automatic,
    Manual
};

enum class ChargeLimitTrust {
    Unknown,
    UserReported,
    Detected
};

enum class ManualGrade {
    NotTested,
    Good,
    Medium,
    Bad
};

enum class DeviceType {
    Unset = 0,
    Laptop,
    Desktop
};

enum class WizardStep {
    What = 0,
    How,
    Criteria,
    Collect,
    Analyze,
    Continue,
    Count
};

struct Metric {
    QString key;
    QString label;
    QString value;
    QString unit;
    QString source;
    bool available = false;
};

struct Criterion {
    QString range;
    QString meaning;
    HealthStatus status = HealthStatus::InsufficientData;
};

struct DiagnosticGuide {
    QString whatTitle;
    QString whatBody;
    QString whyBody;
    QStringList howSteps;
    QVector<Criterion> criteria;
    QString criteriaNote;
    QString limitations;
    QString autoCollectHint;
    QString manualHint;
};

struct DiagnosticSnapshot {
    QVector<Metric> metrics;
    QString userNotes;
    QString manualSummary;
    bool automaticAttempted = false;
    bool automaticSucceeded = false;
    QString automaticMessage;
    CollectionMode mode = CollectionMode::Automatic;
};

struct DiagnosticResult {
    QString moduleId;
    QString moduleTitle;
    HealthStatus status = HealthStatus::NotChecked;
    QString headline;
    QString summary;
    QString details;
    QStringList findings;
    QStringList recommendations;
    QVector<Metric> metrics;
    QString userNotes;
    bool demonstration = false;
    bool interactive = false;
    bool collectionAttempted = false;
    bool collectionSucceeded = false;
    bool userAssessed = false;
    CheckKind checkKind = CheckKind::Automatic;
    ManualGrade manualGrade = ManualGrade::NotTested;
    QDateTime completedAt;
    QString analysisMethod;
    QString statusReason;
};

struct ManualTest {
    QString id;
    QString title;
    QString category;
    QString faultSought;
    QString whyImportant;
    QStringList steps;
    QString whatYouShouldSee;
    QString normalSigns;
    QString problemSigns;
    QString extraNote;
    QString interactiveKind;
};

struct ManualTestResult {
    QString testId;
    ManualGrade grade = ManualGrade::NotTested;
    QString comment;
    QDateTime completedAt;
    QVector<Metric> metrics;
    bool interactiveUsed = false;
};

struct DiskSnapshot {
    QString model;
    QString serial;
    QString interfaceType;
    QString mediaType;
    QString mediaKind;
    QString busType;
    QString deviceStatus;
    int physicalIndex = -1;
    quint64 sizeBytes = 0;
    std::optional<quint64> freeBytes;
    std::optional<bool> predictFailure;
    std::optional<int> storageHealth; // 1 Healthy, 2 Warning, 3 Unhealthy
    std::optional<quint32> wearPercent;
    QString healthText;
    QString operationalStatus;
    QString healthSource;
    QString smartSource;
    std::optional<quint32> nvmeAvailableSpare;
    std::optional<quint32> nvmeSpareThreshold;
    std::optional<quint32> nvmePercentageUsed;
    std::optional<quint32> nvmeCriticalWarning;
    std::optional<quint32> nvmeTemperatureC;
    std::optional<quint64> nvmePowerOnHours;
    std::optional<quint64> nvmeUnsafeShutdowns;
    std::optional<quint64> nvmeMediaErrors;
    QStringList volumeLetters;
    QStringList smartNotes;
};

struct VolumeSnapshot {
    QString letter;
    QString fileSystem;
    quint64 sizeBytes = 0;
    quint64 freeBytes = 0;
};

struct MemoryModuleSnapshot {
    QString manufacturer;
    QString partNumber;
    quint64 capacityBytes = 0;
    quint32 speedMHz = 0;
    QString bankLabel;
    QString memoryType;
};

struct ClaimedSpecs {
    QString manufacturer;
    QString model;
    QString cpu;
    QString gpu;
    QString ram;
    QString ramType;
    QString storage;
    QString displayResolution;
    QString refreshRate;
    QString batteryCapacity;
    QString os;

    bool isEmpty() const;
};

struct ComparisonItem {
    QString field;
    QString claimed;
    QString detected;
    ComparisonOutcome outcome = ComparisonOutcome::Skipped;
    QString difference;
    QString whyImportant;
    QString recommendation;
};

struct ComparisonReport {
    QVector<ComparisonItem> items;
    bool hasMismatch = false;
};

struct IssueFinding {
    QString component;
    QString problem;
    QString data;
    IssueSeverity severity = IssueSeverity::Warning;
    QString confidence;
    QString causes;
    QString recommendation;
};

struct OverallAssessment {
    OverallVerdict verdict = OverallVerdict::Medium;
    int score = 0;
    int coveragePercent = 0;
    int completenessPercent = 0;
    int automaticChecked = 0;
    int automaticTotal = 0;
    int interactiveChecked = 0;
    int interactiveTotal = 0;
    int manualChecked = 0;
    int manualTotal = 0;
    QString headline;
    QString summary;
    QString methodology;
    QVector<IssueFinding> issues;
    QVector<ScoreFactor> scoreBreakdown;
    QStringList verdictReasons;
    QStringList confirmedProblems;
    QStringList suspectedProblems;
    QStringList insufficientItems;
    QStringList untested;
    QStringList warnings;
    QStringList recommendations;
    ComparisonReport comparison;
};

struct NetworkAdapterSnapshot {
    QString name;
    QString adapterKind;
    QString netConnectionId;
    QString mac;
    QString status;
    QString connectionText;
    bool physical = false;
    bool enabled = false;
    std::optional<int> configErrorCode;
};

struct AudioDeviceSnapshot {
    QString name;
    QString status;
    QString pnpId;
    std::optional<int> configErrorCode;
};

struct ThermalZoneSnapshot {
    QString name;
    std::optional<double> temperatureC;
};

struct PnpErrorSnapshot {
    QString name;
    QString pnpClass;
    int configErrorCode = 0;
};

struct BatterySnapshot {
    bool present = false;
    std::optional<int> chargePercent;
    std::optional<bool> onAcPower;
    std::optional<bool> charging;
    std::optional<quint32> designCapacityMWh;
    std::optional<quint32> fullChargeCapacityMWh;
    std::optional<quint32> cycleCount;
    QString chemistry;
    QString name;
    QString statusText;
    QString capacitySource;
    QString designCapacitySource;
    QString fullChargeCapacitySource;
    QString cycleCountSource;
    std::optional<quint32> powercfgDesignCapacityMWh;
    std::optional<quint32> powercfgFullChargeCapacityMWh;
    std::optional<double> remainingPercent;
    std::optional<double> wearPercent;
    HealthStatus healthStatus = HealthStatus::InsufficientData;
    QString healthExplanation;
    std::optional<int> chargeLimitPercent;
    ChargeLimitTrust chargeLimitTrust = ChargeLimitTrust::Unknown;
    QString chargeLimitSource;
    QString chargeLimitMessage;
};

struct GpuAdapterSnapshot {
    QString name;
    QString vendor;
    QString driver;
    QString driverDate;
    QString status;
    quint64 dedicatedVideoMemory = 0;
    quint64 sharedSystemMemory = 0;
    bool software = false;
    bool fromDxgi = false;
    std::optional<int> configErrorCode;
};

struct DisplaySnapshot {
    QString name;
    int width = 0;
    int height = 0;
    double refreshHz = 0.0;
    double scale = 1.0;
};

struct EnumeratedDevice {
    QString name;
    QString manufacturer;
    QString pnpId;
    QString pnpClass;
    QString description;
    QString kind;
    QString source;
};

struct AudioEndpointSnapshot {
    QString name;
    QString formFactor;
    bool capture = false;
    QString source;
};

struct TpmSnapshot {
    bool present = false;
    std::optional<bool> enabled;
    std::optional<bool> activated;
    QString specVersion;
    QString manufacturer;
    QString source;
};

struct HardwareSnapshot {
    QString manufacturer;
    QString model;
    QString serialNumber;
    QString sku;
    QString biosVendor;
    QString biosVersion;
    QString biosDate;
    QString boardManufacturer;
    QString boardProduct;
    QString boardSerial;
    QString cpuName;
    int cpuCores = 0;
    int cpuLogicalProcessors = 0;
    std::optional<quint32> cpuBaseMhz;
    std::optional<quint32> cpuCurrentMhz;
    std::optional<quint32> cpuMaxMhz;
    std::optional<quint32> cpuLoadPercent;
    QString cpuStatus;
    std::optional<int> cpuConfigErrorCode;
    quint64 ramBytes = 0;
    quint64 ramAvailableBytes = 0;
    quint64 ramUsedBytes = 0;
    QString ramType;
    QVector<MemoryModuleSnapshot> memoryModules;
    std::optional<bool> memoryDiagnosticPassed;
    QString memoryDiagnosticText;
    QDateTime memoryDiagnosticAt;
    QString gpuName;
    QString gpuDriver;
    quint64 gpuMemoryBytes = 0;
    QVector<GpuAdapterSnapshot> gpus;
    QString osName;
    QString osVersion;
    QString osArchitecture;
    QVector<DiskSnapshot> disks;
    QVector<VolumeSnapshot> volumes;
    BatterySnapshot battery;
    QVector<DisplaySnapshot> displays;
    QVector<NetworkAdapterSnapshot> networks;
    QVector<AudioDeviceSnapshot> audioDevices;
    QVector<AudioEndpointSnapshot> audioEndpoints;
    QStringList imagingDevices;
    QVector<EnumeratedDevice> keyboards;
    QVector<EnumeratedDevice> touchpads;
    QVector<EnumeratedDevice> mice;
    QVector<EnumeratedDevice> cameras;
    QVector<EnumeratedDevice> bluetoothAdapters;
    QVector<EnumeratedDevice> usbControllers;
    QVector<EnumeratedDevice> usbDevices;
    QVector<EnumeratedDevice> cardReaders;
    QVector<EnumeratedDevice> opticalDrives;
    QVector<EnumeratedDevice> fingerprintReaders;
    QVector<EnumeratedDevice> coolingDevices;
    QVector<EnumeratedDevice> otherDevices;
    TpmSnapshot tpm;
    int pcSystemType = 0;
    QVector<int> chassisTypes;
    QString chassisTypeSource;
    QVector<ThermalZoneSnapshot> thermals;
    QVector<PnpErrorSnapshot> pnpErrors;
    QStringList recentCriticalEvents;
    int unexpectedShutdowns = 0;
    std::optional<double> cpuTemperatureC;
    QStringList notes;
    QDateTime collectedAt;
    bool collected = false;
    bool collectedOnWorker = false;
};

QString overallVerdictLabel(OverallVerdict verdict);
QString overallVerdictHint(OverallVerdict verdict);
QString scoreEvidenceLabel(ScoreEvidence evidence);
QString comparisonOutcomeLabel(ComparisonOutcome outcome);
QString issueSeverityLabel(IssueSeverity severity);
QJsonObject claimedSpecsToJson(const ClaimedSpecs &specs);
ClaimedSpecs claimedSpecsFromJson(const QJsonObject &object);

QString healthStatusLabel(HealthStatus status);
QString healthStatusHint(HealthStatus status);
QString batteryHealthCode(HealthStatus status);
QString chargeLimitTrustLabel(ChargeLimitTrust trust);
QString checkKindLabel(CheckKind kind);
QString manualGradeLabel(ManualGrade grade);
HealthStatus healthStatusFromManualGrade(ManualGrade grade);
ManualGrade manualGradeFromHealthStatus(HealthStatus status);
QString collectionModeLabel(CollectionMode mode);
QString formatBytes(quint64 bytes);
QString wizardStepTitle(WizardStep step);
QString deviceTypeLabel(DeviceType type);
QString deviceTypeCode(DeviceType type);
DeviceType deviceTypeFromCode(const QString &code);

} // namespace lc
