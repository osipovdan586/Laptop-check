#include "HardwareInfo/HardwareInfo.h"
#include "HardwareInfo/PnpEnumerator.h"
#include "HardwareInfo/WmiClient.h"
#include "BatteryDiagnostics/BatteryHealth.h"

#include <cstddef>
#include <cstring>
#include <QAudioDevice>
#include <QCameraDevice>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QGuiApplication>
#include <QMap>
#include <QMediaDevices>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QSysInfo>
#include <QVariant>

#ifdef Q_OS_WIN
#include <windows.h>
#include <winternl.h>
#include <powrprof.h>
#include <winioctl.h>
#include <ntddstor.h>
#include <dxgi.h>
#include "i18n/I18n.h"
#ifndef READ_ATTRIBUTES
#define READ_ATTRIBUTES 0xD0
#endif
#ifndef SMART_CYL_LOW
#define SMART_CYL_LOW 0x4F
#endif
#ifndef SMART_CYL_HI
#define SMART_CYL_HI 0xC2
#endif
#ifndef SMART_CMD
#define SMART_CMD 0xB0
#endif
#ifndef SMART_RCV_DRIVE_DATA
#define SMART_RCV_DRIVE_DATA CTL_CODE(IOCTL_DISK_BASE, 0x0022, METHOD_BUFFERED, FILE_READ_ACCESS | FILE_WRITE_ACCESS)
#endif
#endif

namespace lc {
namespace {

QString mapString(const QMap<QString, QVariant> &row, const QString &key)
{
    return row.value(key).toString().trimmed();
}

quint64 mapUInt64(const QMap<QString, QVariant> &row, const QString &key)
{
    const QVariant value = row.value(key);
    if (!value.isValid() || value.toString().trimmed().isEmpty()) {
        return 0;
    }
    return value.toULongLong();
}

QString formatCimDate(const QString &raw)
{
    const QString digits = raw.left(8);
    const QDate date = QDate::fromString(digits, QStringLiteral("yyyyMMdd"));
    if (date.isValid()) {
        return date.toString(QStringLiteral("dd.MM.yyyy"));
    }
    return raw.trimmed();
}

QString digitsOnly(const QString &text)
{
    QString result;
    for (const QChar ch : text) {
        if (ch.isDigit()) {
            result += ch;
        }
    }
    return result;
}

#ifdef Q_OS_WIN
QString smbiosString(const unsigned char *entry, int formattedLength, int index)
{
    if (index <= 0 || formattedLength <= 0) {
        return {};
    }
    const char *cursor = reinterpret_cast<const char *>(entry + formattedLength);
    for (int i = 1; i < index; ++i) {
        if (*cursor == 0) {
            return {};
        }
        cursor += std::strlen(cursor) + 1;
    }
    return QString::fromLatin1(cursor).trimmed();
}

void fillSmbiosFirmware(HardwareSnapshot &snapshot)
{
    constexpr DWORD kRawSmbios = 0x52534D42; // 'RSMB'
    const DWORD needed = GetSystemFirmwareTable(kRawSmbios, 0, nullptr, 0);
    if (needed < 8) {
        return;
    }
    QByteArray buffer(static_cast<int>(needed), 0);
    if (GetSystemFirmwareTable(kRawSmbios, 0, buffer.data(), needed) != needed) {
        return;
    }
    const auto *raw = reinterpret_cast<const unsigned char *>(buffer.constData());
    const quint32 length = *reinterpret_cast<const quint32 *>(raw + 4);
    const unsigned char *table = raw + 8;
    const unsigned char *end = raw + buffer.size();
    if (table + length < end) {
        end = table + length;
    }
    const unsigned char *cursor = table;
    while (cursor + 4 <= end) {
        const unsigned char type = cursor[0];
        const unsigned char formattedLength = cursor[1];
        if (formattedLength < 4 || cursor + formattedLength > end) {
            break;
        }
        if (type == 0 && formattedLength > 8) {
            if (snapshot.biosVendor.isEmpty()) {
                snapshot.biosVendor = smbiosString(cursor, formattedLength, cursor[4]);
            }
            if (snapshot.biosVersion.isEmpty()) {
                snapshot.biosVersion = smbiosString(cursor, formattedLength, cursor[5]);
            }
            if (snapshot.biosDate.isEmpty()) {
                snapshot.biosDate = smbiosString(cursor, formattedLength, cursor[8]);
            }
        } else if (type == 2 && formattedLength > 5) {
            if (snapshot.boardManufacturer.isEmpty()) {
                snapshot.boardManufacturer = smbiosString(cursor, formattedLength, cursor[4]);
            }
            if (snapshot.boardProduct.isEmpty()) {
                snapshot.boardProduct = smbiosString(cursor, formattedLength, cursor[5]);
            }
        }
        const unsigned char *next = cursor + formattedLength;
        while (next + 1 < end && !(next[0] == 0 && next[1] == 0)) {
            ++next;
        }
        cursor = next + 2;
        if (type == 127) {
            break;
        }
    }
}
#endif

QString runHidden(const QString &program, const QStringList &arguments, int timeoutMs, QByteArray *stderrOut = nullptr)
{
    QProcess process;
#ifdef Q_OS_WIN
    process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
        args->flags |= CREATE_NO_WINDOW;
    });
#endif
    process.start(program, arguments);
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished(2000);
        return {};
    }
    if (stderrOut != nullptr) {
        *stderrOut = process.readAllStandardError();
    }
    return QString::fromLocal8Bit(process.readAllStandardOutput());
}

#ifdef Q_OS_WIN
QString registryString(HKEY root, const wchar_t *path, const wchar_t *name)
{
    HKEY key = nullptr;
    if (RegOpenKeyExW(root, path, 0, KEY_READ, &key) != ERROR_SUCCESS) {
        return {};
    }

    wchar_t buffer[512];
    DWORD size = sizeof(buffer);
    DWORD type = 0;
    const LONG status = RegQueryValueExW(key, name, nullptr, &type, reinterpret_cast<LPBYTE>(buffer), &size);
    RegCloseKey(key);
    if (status != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) {
        return {};
    }
    return QString::fromWCharArray(buffer).trimmed();
}

DWORD registryDword(HKEY root, const wchar_t *path, const wchar_t *name)
{
    HKEY key = nullptr;
    if (RegOpenKeyExW(root, path, 0, KEY_READ, &key) != ERROR_SUCCESS) {
        return 0;
    }
    DWORD value = 0;
    DWORD size = sizeof(value);
    DWORD type = 0;
    const LONG status = RegQueryValueExW(key, name, nullptr, &type, reinterpret_cast<LPBYTE>(&value), &size);
    RegCloseKey(key);
    if (status != ERROR_SUCCESS || type != REG_DWORD) {
        return 0;
    }
    return value;
}

QString mediaKindFromType(int mediaType)
{
    switch (mediaType) {
    case 3:
        return QStringLiteral("HDD");
    case 4:
        return QStringLiteral("SSD");
    case 5:
        return QStringLiteral("Storage Class Memory");
    default:
        return {};
    }
}

QString busTypeName(int busType)
{
    switch (busType) {
    case 7:
        return QStringLiteral("USB");
    case 8:
        return QStringLiteral("RAID");
    case 9:
        return QStringLiteral("iSCSI");
    case 10:
        return QStringLiteral("SAS");
    case 11:
        return QStringLiteral("SATA");
    case 12:
        return QStringLiteral("SD");
    case 13:
        return QStringLiteral("MMC");
    case 16:
        return QStringLiteral("File Backed Virtual");
    case 17:
        return QStringLiteral("NVMe");
    default:
        return {};
    }
}

QString storageHealthText(int health)
{
    switch (health) {
    case 1:
        return QStringLiteral("Healthy");
    case 2:
        return QStringLiteral("Warning");
    case 3:
        return QStringLiteral("Unhealthy");
    default:
        return QStringLiteral("Unknown");
    }
}

void parseAtaSmart(const QByteArray &raw, DiskSnapshot &disk)
{
    if (raw.size() < 362) {
        return;
    }
    const auto attributeAt = [&](int id) -> qint64 {
        for (int i = 0; i < 30; ++i) {
            const int offset = 2 + i * 12;
            if (offset + 11 >= raw.size()) {
                break;
            }
            const unsigned char attrId = static_cast<unsigned char>(raw.at(offset));
            if (attrId != static_cast<unsigned char>(id)) {
                continue;
            }
            qint64 value = 0;
            for (int b = 0; b < 6; ++b) {
                value |= static_cast<qint64>(static_cast<unsigned char>(raw.at(offset + 5 + b))) << (8 * b);
            }
            return value;
        }
        return -1;
    };

    const qint64 realloc = attributeAt(5);
    const qint64 pending = attributeAt(197);
    const qint64 uncorrectable = attributeAt(198);
    const qint64 reportedUnc = attributeAt(187);
    if (realloc >= 0) {
        disk.smartNotes << I18n::t("Reallocated sectors (SMART 5): %1").arg(realloc);
    }
    if (pending >= 0) {
        disk.smartNotes << I18n::t("Deferred sectors (SMART 197): %1").arg(pending);
    }
    if (uncorrectable >= 0) {
        disk.smartNotes << I18n::t("Unrecoverable sectors (SMART 198): %1").arg(uncorrectable);
    }
    if (reportedUnc >= 0) {
        disk.smartNotes << I18n::t("Reports of unrecoverable errors (SMART 187): %1").arg(reportedUnc);
    }
}

HANDLE openPhysicalDrive(int diskIndex, DWORD access)
{
    const QString path = QStringLiteral("\\\\.\\PhysicalDrive%1").arg(diskIndex);
    return CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()),
                       access,
                       FILE_SHARE_READ | FILE_SHARE_WRITE,
                       nullptr,
                       OPEN_EXISTING,
                       0,
                       nullptr);
}

std::optional<bool> seekPenaltyIsHdd(int diskIndex)
{
    HANDLE handle = openPhysicalDrive(diskIndex, 0);
    if (handle == INVALID_HANDLE_VALUE) {
        return std::nullopt;
    }

    STORAGE_PROPERTY_QUERY query;
    ZeroMemory(&query, sizeof(query));
    query.PropertyId = StorageDeviceSeekPenaltyProperty;
    query.QueryType = PropertyStandardQuery;
    DEVICE_SEEK_PENALTY_DESCRIPTOR descriptor;
    ZeroMemory(&descriptor, sizeof(descriptor));
    DWORD returned = 0;
    const BOOL ok = DeviceIoControl(handle,
                                    IOCTL_STORAGE_QUERY_PROPERTY,
                                    &query,
                                    sizeof(query),
                                    &descriptor,
                                    sizeof(descriptor),
                                    &returned,
                                    nullptr);
    CloseHandle(handle);
    if (!ok) {
        return std::nullopt;
    }
    return descriptor.IncursSeekPenalty != FALSE;
}

void readAtaSmartIoctl(int diskIndex, DiskSnapshot &disk)
{
    HANDLE handle = openPhysicalDrive(diskIndex, GENERIC_READ | GENERIC_WRITE);
    if (handle == INVALID_HANDLE_VALUE) {
        handle = openPhysicalDrive(diskIndex, GENERIC_READ);
    }
    if (handle == INVALID_HANDLE_VALUE) {
        return;
    }

    SENDCMDINPARAMS inParams;
    ZeroMemory(&inParams, sizeof(inParams));
    inParams.cBufferSize = 512;
    inParams.irDriveRegs.bFeaturesReg = READ_ATTRIBUTES;
    inParams.irDriveRegs.bSectorCountReg = 1;
    inParams.irDriveRegs.bCylLowReg = SMART_CYL_LOW;
    inParams.irDriveRegs.bCylHighReg = SMART_CYL_HI;
    inParams.irDriveRegs.bDriveHeadReg = 0xA0;
    inParams.irDriveRegs.bCommandReg = SMART_CMD;
    inParams.bDriveNumber = static_cast<BYTE>(diskIndex);

    QByteArray outBuffer(static_cast<int>(sizeof(SENDCMDOUTPARAMS) + 512), 0);
    DWORD returned = 0;
    const BOOL ok = DeviceIoControl(handle,
                                    SMART_RCV_DRIVE_DATA,
                                    &inParams,
                                    sizeof(inParams),
                                    outBuffer.data(),
                                    static_cast<DWORD>(outBuffer.size()),
                                    &returned,
                                    nullptr);
    CloseHandle(handle);
    if (!ok) {
        return;
    }
    auto *outParams = reinterpret_cast<SENDCMDOUTPARAMS *>(outBuffer.data());
    parseAtaSmart(QByteArray(reinterpret_cast<const char *>(outParams->bBuffer), 512), disk);
    disk.smartSource = QStringLiteral("IOCTL SMART_RCV_DRIVE_DATA (ATA)");
}

struct NvmeProtocolSpecificData {
    ULONG protocolType;
    ULONG dataType;
    ULONG protocolDataRequestValue;
    ULONG protocolDataRequestSubValue;
    ULONG protocolDataOffset;
    ULONG protocolDataLength;
    ULONG fixedProtocolReturnData;
    ULONG protocolDataRequestSubValue2;
    ULONG protocolDataRequestSubValue3;
    ULONG protocolDataRequestSubValue4;
};

quint64 nvmeLe128ToU64(const unsigned char *bytes)
{
    quint64 value = 0;
    for (int i = 0; i < 8; ++i) {
        value |= static_cast<quint64>(bytes[i]) << (8 * i);
    }
    return value;
}

void readNvmeSmartIoctl(int diskIndex, DiskSnapshot &disk)
{
    HANDLE handle = openPhysicalDrive(diskIndex, 0);
    if (handle == INVALID_HANDLE_VALUE) {
        handle = openPhysicalDrive(diskIndex, GENERIC_READ);
    }
    if (handle == INVALID_HANDLE_VALUE) {
        if (disk.smartSource.isEmpty()) {
            disk.smartSource = I18n::t("NVMe IOCTL: no access to PhysicalDrive");
        }
        return;
    }

    const DWORD dataLength = 512;
    const DWORD headerSize = static_cast<DWORD>(sizeof(STORAGE_PROPERTY_QUERY) + sizeof(NvmeProtocolSpecificData));
    QByteArray buffer(static_cast<int>(headerSize + dataLength), 0);
    auto *query = reinterpret_cast<STORAGE_PROPERTY_QUERY *>(buffer.data());
    query->PropertyId = static_cast<STORAGE_PROPERTY_ID>(50);
    query->QueryType = PropertyStandardQuery;
    auto *protocol = reinterpret_cast<NvmeProtocolSpecificData *>(query->AdditionalParameters);
    protocol->protocolType = 3; // ProtocolTypeNvme
    protocol->dataType = 2;     // NVMeDataTypeLogPage
    protocol->protocolDataRequestValue = 2; // SMART / Health Information
    protocol->protocolDataRequestSubValue = 0xFFFFFFFF;
    protocol->protocolDataOffset = sizeof(NvmeProtocolSpecificData);
    protocol->protocolDataLength = dataLength;

    QByteArray out(static_cast<int>(headerSize + dataLength), 0);
    DWORD returned = 0;
    const BOOL ok = DeviceIoControl(handle,
                                    IOCTL_STORAGE_QUERY_PROPERTY,
                                    buffer.data(),
                                    static_cast<DWORD>(buffer.size()),
                                    out.data(),
                                    static_cast<DWORD>(out.size()),
                                    &returned,
                                    nullptr);
    const DWORD error = GetLastError();
    CloseHandle(handle);
    if (!ok || returned < 16) {
        if (disk.smartSource.isEmpty()) {
            disk.smartSource = I18n::t("NVMe SMART log is unavailable (Win32 %1)").arg(error);
        }
        return;
    }

    struct ProtocolDescriptor {
        ULONG version;
        ULONG size;
        NvmeProtocolSpecificData protocol;
    };
    const auto *descriptor = reinterpret_cast<const ProtocolDescriptor *>(out.constData());
    const ULONG dataOffset = descriptor->protocol.protocolDataOffset;
    const int logOffset = static_cast<int>(offsetof(ProtocolDescriptor, protocol) + dataOffset);
    if (dataOffset == 0 || logOffset + 6 > out.size()) {
        if (disk.smartSource.isEmpty()) {
            disk.smartSource = I18n::t("NVMe SMART log: empty descriptor");
        }
        return;
    }
    const unsigned char *log = reinterpret_cast<const unsigned char *>(out.constData() + logOffset);
    disk.nvmeCriticalWarning = log[0];
    const quint16 kelvin = static_cast<quint16>(log[1] | (log[2] << 8));
    if (kelvin > 173) {
        disk.nvmeTemperatureC = kelvin - 273;
    }
    disk.nvmeAvailableSpare = log[3];
    disk.nvmeSpareThreshold = log[4];
    disk.nvmePercentageUsed = log[5];
    disk.nvmePowerOnHours = nvmeLe128ToU64(log + 128);
    disk.nvmeUnsafeShutdowns = nvmeLe128ToU64(log + 144);
    disk.nvmeMediaErrors = nvmeLe128ToU64(log + 160);
    disk.wearPercent = disk.nvmePercentageUsed;
    disk.smartSource = QStringLiteral("IOCTL NVMe Identify/Log page 0x02");
    disk.smartNotes << QStringLiteral("NVMe Percentage Used: %1%").arg(*disk.nvmePercentageUsed);
    disk.smartNotes << I18n::t("NVMe Available Spare: %1% (threshold %2%)")
                           .arg(*disk.nvmeAvailableSpare)
                           .arg(*disk.nvmeSpareThreshold);
    disk.smartNotes << QStringLiteral("NVMe Critical Warning: 0x%1")
                           .arg(*disk.nvmeCriticalWarning, 2, 16, QLatin1Char('0'));
    if (disk.nvmeTemperatureC) {
        disk.smartNotes << I18n::t("NVMe temperature: %1 °C").arg(*disk.nvmeTemperatureC);
    }
    disk.smartNotes << QStringLiteral("NVMe Power On Hours: %1").arg(*disk.nvmePowerOnHours);
    disk.smartNotes << QStringLiteral("NVMe Unsafe Shutdowns: %1").arg(*disk.nvmeUnsafeShutdowns);
    disk.smartNotes << QStringLiteral("NVMe Media Errors: %1").arg(*disk.nvmeMediaErrors);
}

QString wmiObjectId(const QString &path, const QString &key)
{
    const QRegularExpression rx(key + QStringLiteral("=\"([^\"]+)\""));
    const auto match = rx.match(path);
    return match.hasMatch() ? match.captured(1) : QString();
}

#endif

void parseBatteryReport(const QString &html, BatterySnapshot &battery)
{
    QString scope = html;
    const int installed = html.indexOf(QStringLiteral("Installed batteries"), 0, Qt::CaseInsensitive);
    if (installed >= 0) {
        const int recent = html.indexOf(QStringLiteral("Recent usage"), installed, Qt::CaseInsensitive);
        scope = html.mid(installed, recent > installed ? recent - installed : 4000);
    }
    scope.replace(QChar(0x00A0), QLatin1Char(' '));
    scope.replace(QRegularExpression(QStringLiteral("<[^>]+>")), QStringLiteral(" "));
    const auto capture = [&](const QString &label) -> std::optional<quint32> {
        const QRegularExpression rx(
            QStringLiteral("(?<!AT )") + label
                + QStringLiteral("[^0-9]{0,80}([0-9][0-9 ]{2,})\\s*mWh"),
            QRegularExpression::CaseInsensitiveOption);
        const auto match = rx.match(scope);
        if (!match.hasMatch()) {
            return std::nullopt;
        }
        const QString number = digitsOnly(match.captured(1));
        if (number.isEmpty()) {
            return std::nullopt;
        }
        return number.toUInt();
    };

    const auto design = capture(QStringLiteral("DESIGN CAPACITY"));
    const auto full = capture(QStringLiteral("FULL CHARGE CAPACITY"));
    if (design.has_value() && *design > 0) {
        battery.powercfgDesignCapacityMWh = design;
        if (!battery.designCapacityMWh.has_value()) {
            battery.designCapacityMWh = design;
            battery.designCapacitySource = QStringLiteral("powercfg /batteryreport");
            battery.capacitySource = QStringLiteral("powercfg /batteryreport");
        }
    }
    if (full.has_value() && *full > 0) {
        battery.powercfgFullChargeCapacityMWh = full;
        if (!battery.fullChargeCapacityMWh.has_value()) {
            battery.fullChargeCapacityMWh = full;
            battery.fullChargeCapacitySource = QStringLiteral("powercfg /batteryreport");
            if (battery.capacitySource.isEmpty()) {
                battery.capacitySource = QStringLiteral("powercfg /batteryreport");
            }
        }
    }
    if (!battery.cycleCount.has_value() || *battery.cycleCount == 0) {
        const QRegularExpression cycleRx(
            QStringLiteral("CYCLE COUNT[^0-9]{0,80}([1-9][0-9]{0,5})"),
            QRegularExpression::CaseInsensitiveOption);
        const auto cycleMatch = cycleRx.match(scope);
        if (cycleMatch.hasMatch()) {
            const quint32 cycles = cycleMatch.captured(1).toUInt();
            if (cycles > 0) {
                battery.cycleCount = cycles;
                battery.cycleCountSource = QStringLiteral("powercfg /batteryreport");
            }
        }
    }
}

std::optional<int> normalizeChargeLimit(qint64 raw)
{
    if (raw >= 20 && raw <= 100) {
        return static_cast<int>(raw);
    }
    if (raw >= 200 && raw <= 1000 && raw % 10 == 0) {
        return static_cast<int>(raw / 10);
    }
    return std::nullopt;
}

std::optional<int> intFromVariant(const QVariant &value)
{
    if (!value.isValid() || value.toString().trimmed().isEmpty()) {
        return std::nullopt;
    }
    bool ok = false;
    const qint64 number = value.toLongLong(&ok);
    if (ok) {
        return normalizeChargeLimit(number);
    }
    const QString text = value.toString().trimmed();
    const QRegularExpression rx(QStringLiteral("(\\d{2,3})\\s*%"));
    const auto match = rx.match(text);
    if (match.hasMatch()) {
        return normalizeChargeLimit(match.captured(1).toLongLong());
    }
    return normalizeChargeLimit(text.toLongLong(&ok));
}

bool acceptChargeLimit(BatterySnapshot &battery, int percent, const QString &source)
{
    if (battery.chargeLimitPercent.has_value()) {
        return false;
    }
    battery.chargeLimitPercent = percent;
    battery.chargeLimitTrust = ChargeLimitTrust::Detected;
    battery.chargeLimitSource = source;
    return true;
}

void tryRegistryChargeLimit(BatterySnapshot &battery, const QString &path, const QStringList &valueNames)
{
    if (battery.chargeLimitPercent.has_value()) {
        return;
    }
    QSettings registry(path, QSettings::NativeFormat);
    for (const QString &name : valueNames) {
        const std::optional<int> limit = intFromVariant(registry.value(name));
        if (limit.has_value()) {
            acceptChargeLimit(battery, *limit,
                              QStringLiteral("Registry %1\\%2").arg(path, name));
            return;
        }
    }
}

void tryWmiChargeLimit(BatterySnapshot &battery,
                       WmiClient &wmi,
                       const QString &wql,
                       const QString &nameSpace,
                       const QStringList &fields)
{
    if (battery.chargeLimitPercent.has_value() || !wmi.isReady()) {
        return;
    }
    const auto rows = wmi.query(wql, nameSpace);
    for (const auto &row : rows) {
        for (const QString &field : fields) {
            const std::optional<int> limit = intFromVariant(row.value(field));
            if (limit.has_value()) {
                acceptChargeLimit(battery, *limit,
                                  QStringLiteral("WMI %1 %2.%3").arg(nameSpace, wql.section(' ', -1), field));
                return;
            }
        }
    }
}

void detectChargeLimit(BatterySnapshot &battery, WmiClient &wmi)
{
    // Charge Limit is not part of GetSystemPowerStatus, Win32_Battery charge %,
    // or powercfg /batteryreport. Never infer it from the current charge level.
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\ASUS\\ASUS System Control Interface\\AsusOptimization\\ASUSBatteryHealth"),
                           {QStringLiteral("ChargingLimit"), QStringLiteral("BatteryHealthCharging"),
                            QStringLiteral("ChargeLimit")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\ASUS\\ASUS System Control Interface V2\\ASUSBatteryHealth"),
                           {QStringLiteral("ChargingLimit"), QStringLiteral("BatteryHealthCharging")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\MSI\\MSI Center"),
                           {QStringLiteral("ChargeLimit"), QStringLiteral("BatteryChargeLimit"),
                            QStringLiteral("ChargingLimit")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\MSI\\MSI Center\\Settings"),
                           {QStringLiteral("ChargeLimit"), QStringLiteral("BatteryChargeLimit"),
                            QStringLiteral("ChargingLimit")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_CURRENT_USER\\Software\\MSI\\MSI Center"),
                           {QStringLiteral("ChargeLimit"), QStringLiteral("BatteryChargeLimit")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Lenovo\\PWRMGRV"),
                           {QStringLiteral("ChargeStop"), QStringLiteral("StopThreshold"),
                            QStringLiteral("ChargeLimit")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_CURRENT_USER\\Software\\Lenovo\\PWRMGRV\\ConfData"),
                           {QStringLiteral("ChargeStop"), QStringLiteral("StopThreshold")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Dell\\CommandPowerManager"),
                           {QStringLiteral("CustomChargeStop"), QStringLiteral("ChargeStop"),
                            QStringLiteral("PeakShiftBatteryThreshold")});
    tryRegistryChargeLimit(battery,
                           QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Hewlett-Packard\\HP Power Manager"),
                           {QStringLiteral("ChargeLimit"), QStringLiteral("MaxChargePercent")});

    tryWmiChargeLimit(battery, wmi,
                      QStringLiteral("SELECT StartValue, StopValue FROM Lenovo_BatteryChargeThreshold"),
                      QStringLiteral("ROOT\\WMI"),
                      {QStringLiteral("StopValue"), QStringLiteral("StartValue")});
    tryWmiChargeLimit(battery, wmi,
                      QStringLiteral("SELECT StopThreshold, StartThreshold FROM Lenovo_SetBatteryChargeThreshold"),
                      QStringLiteral("ROOT\\WMI"),
                      {QStringLiteral("StopThreshold"), QStringLiteral("StartThreshold")});
    if (!battery.chargeLimitPercent.has_value() && wmi.isReady()) {
        const auto hpRows = wmi.query(QStringLiteral("SELECT Name, Value, CurrentValue FROM HP_BIOSSetting"),
                                      QStringLiteral("ROOT\\HP\\InstrumentedBIOS"));
        for (const auto &row : hpRows) {
            const QString name = mapString(row, QStringLiteral("Name")).toLower();
            if (!name.contains(QStringLiteral("battery"))
                && !name.contains(QStringLiteral("charge"))
                && !name.contains(QStringLiteral("conservation"))) {
                continue;
            }
            std::optional<int> limit = intFromVariant(row.value(QStringLiteral("CurrentValue")));
            if (!limit.has_value()) {
                limit = intFromVariant(row.value(QStringLiteral("Value")));
            }
            if (limit.has_value()) {
                acceptChargeLimit(battery, *limit,
                                  QStringLiteral("WMI ROOT\\HP\\InstrumentedBIOS HP_BIOSSetting.%1")
                                      .arg(mapString(row, QStringLiteral("Name"))));
                break;
            }
        }
    }
}

void parseMemoryDiagnostic(const QString &text, HardwareSnapshot &snapshot)
{
    if (text.trimmed().isEmpty()) {
        return;
    }
    snapshot.memoryDiagnosticText = text.simplified().left(400);
    const QString lower = text.toLower();
    if (lower.contains(QStringLiteral("hardware errors"))
        || (lower.contains(I18n::t("detected")) && lower.contains(I18n::t("ERR")))) {
        snapshot.memoryDiagnosticPassed = false;
    } else if (lower.contains(QStringLiteral("no errors"))
               || lower.contains(I18n::t("No errors found"))
               || lower.contains(I18n::t("Not found")) ) {
        snapshot.memoryDiagnosticPassed = true;
    }

    const QRegularExpression dateRx(QStringLiteral("(\\d{2}\\.\\d{2}\\.\\d{4}|\\d{4}-\\d{2}-\\d{2}|\\d{1,2}/\\d{1,2}/\\d{4})"));
    const auto dateMatch = dateRx.match(text);
    if (dateMatch.hasMatch()) {
        QDateTime parsed = QDateTime::fromString(dateMatch.captured(1), QStringLiteral("dd.MM.yyyy"));
        if (!parsed.isValid()) {
            parsed = QDateTime::fromString(dateMatch.captured(1), Qt::ISODate);
        }
        if (parsed.isValid()) {
            snapshot.memoryDiagnosticAt = parsed;
        }
    }
}

} // namespace

HardwareSnapshot HardwareInfo::collect() const
{
    HardwareSnapshot snapshot = collectSystem();
    snapshot.displays = collectDisplays();
    return snapshot;
}

QVector<DisplaySnapshot> HardwareInfo::collectDisplays()
{
    QVector<DisplaySnapshot> displays;
    if (qGuiApp == nullptr) {
        return displays;
    }
    const auto screens = qGuiApp->screens();
    for (QScreen *screen : screens) {
        if (screen == nullptr) {
            continue;
        }
        DisplaySnapshot display;
        display.name = screen->name();
        display.scale = screen->devicePixelRatio();
        display.width = qRound(static_cast<double>(screen->size().width()) * display.scale);
        display.height = qRound(static_cast<double>(screen->size().height()) * display.scale);
        display.refreshHz = screen->refreshRate();
        displays.push_back(display);
    }
    return displays;
}

HardwareSnapshot HardwareInfo::collectSystem() const
{
    HardwareSnapshot snapshot;
    snapshot.osArchitecture = QSysInfo::currentCpuArchitecture();
    snapshot.osName = QSysInfo::prettyProductName();
    snapshot.osVersion = QSysInfo::kernelVersion();
    snapshot.collectedOnWorker = true;
    fillIdentity(snapshot);
    fillCpu(snapshot);
    fillMemory(snapshot);
    fillGpu(snapshot);
    fillStorage(snapshot);
    fillBattery(snapshot);
    fillDisplaysNative(snapshot);
    fillNetwork(snapshot);
    fillAudio(snapshot);
    fillThermal(snapshot);
    fillPeripherals(snapshot);
    fillWindowsHealth(snapshot);
    snapshot.collectedAt = QDateTime::currentDateTime();
    snapshot.collected = true;
    return snapshot;
}

void HardwareInfo::fillIdentity(HardwareSnapshot &snapshot) const
{
#ifdef Q_OS_WIN
    snapshot.manufacturer = registryString(HKEY_LOCAL_MACHINE,
                                           L"HARDWARE\\DESCRIPTION\\System\\BIOS",
                                           L"SystemManufacturer");
    snapshot.model = registryString(HKEY_LOCAL_MACHINE,
                                    L"HARDWARE\\DESCRIPTION\\System\\BIOS",
                                    L"SystemProductName");
    snapshot.sku = registryString(HKEY_LOCAL_MACHINE,
                                  L"HARDWARE\\DESCRIPTION\\System\\BIOS",
                                  L"SystemSKU");
    snapshot.biosVendor = registryString(HKEY_LOCAL_MACHINE,
                                         L"HARDWARE\\DESCRIPTION\\System\\BIOS",
                                         L"BIOSVendor");
    snapshot.biosVersion = registryString(HKEY_LOCAL_MACHINE,
                                          L"HARDWARE\\DESCRIPTION\\System\\BIOS",
                                          L"BIOSVersion");
    snapshot.biosDate = registryString(HKEY_LOCAL_MACHINE,
                                       L"HARDWARE\\DESCRIPTION\\System\\BIOS",
                                       L"BIOSReleaseDate");
    snapshot.cpuName = registryString(HKEY_LOCAL_MACHINE,
                                      L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                                      L"ProcessorNameString");
#endif

    WmiClient wmi;
    if (!wmi.isReady()) {
        snapshot.notes << I18n::t("WMI is unavailable: %1.").arg(wmi.lastError());
#ifdef Q_OS_WIN
        fillSmbiosFirmware(snapshot);
#endif
        return;
    }

    const auto computers = wmi.query(QStringLiteral(
        "SELECT Manufacturer, Model, SystemSKUNumber, PCSystemType FROM Win32_ComputerSystem"));
    if (!computers.isEmpty()) {
        if (snapshot.manufacturer.isEmpty()) {
            snapshot.manufacturer = mapString(computers.first(), QStringLiteral("Manufacturer"));
        }
        if (snapshot.model.isEmpty()) {
            snapshot.model = mapString(computers.first(), QStringLiteral("Model"));
        }
        if (snapshot.sku.isEmpty()) {
            snapshot.sku = mapString(computers.first(), QStringLiteral("SystemSKUNumber"));
        }
        snapshot.pcSystemType = computers.first().value(QStringLiteral("PCSystemType")).toInt();
    }

    const auto enclosures = wmi.query(QStringLiteral("SELECT ChassisTypes FROM Win32_SystemEnclosure"));
    for (const auto &row : enclosures) {
        const QVariant raw = row.value(QStringLiteral("ChassisTypes"));
        snapshot.chassisTypeSource = QStringLiteral("Win32_SystemEnclosure.ChassisTypes");
        const QVariantList list = raw.toList();
        if (!list.isEmpty()) {
            for (const QVariant &item : list) {
                const int type = item.toInt();
                if (type > 0 && !snapshot.chassisTypes.contains(type)) {
                    snapshot.chassisTypes << type;
                }
            }
        } else {
            const int type = raw.toInt();
            if (type > 0 && !snapshot.chassisTypes.contains(type)) {
                snapshot.chassisTypes << type;
            }
        }
    }

    const auto bios = wmi.query(QStringLiteral("SELECT Manufacturer, SMBIOSBIOSVersion, ReleaseDate, SerialNumber FROM Win32_BIOS"));
    if (!bios.isEmpty()) {
        snapshot.serialNumber = mapString(bios.first(), QStringLiteral("SerialNumber"));
        if (snapshot.biosVendor.isEmpty()) {
            snapshot.biosVendor = mapString(bios.first(), QStringLiteral("Manufacturer"));
        }
        if (snapshot.biosVersion.isEmpty()) {
            snapshot.biosVersion = mapString(bios.first(), QStringLiteral("SMBIOSBIOSVersion"));
        }
    }

    const auto boards = wmi.query(QStringLiteral(
        "SELECT Manufacturer, Product, SerialNumber FROM Win32_BaseBoard"));
    if (!boards.isEmpty()) {
        snapshot.boardManufacturer = mapString(boards.first(), QStringLiteral("Manufacturer"));
        snapshot.boardProduct = mapString(boards.first(), QStringLiteral("Product"));
        snapshot.boardSerial = mapString(boards.first(), QStringLiteral("SerialNumber"));
    }

#ifdef Q_OS_WIN
    fillSmbiosFirmware(snapshot);
#endif
}

void HardwareInfo::fillCpu(HardwareSnapshot &snapshot) const
{
#ifdef Q_OS_WIN
    SYSTEM_INFO systemInfo;
    GetNativeSystemInfo(&systemInfo);
    snapshot.cpuLogicalProcessors = static_cast<int>(systemInfo.dwNumberOfProcessors);

    const DWORD mhz = registryDword(HKEY_LOCAL_MACHINE,
                                    L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                                    L"~MHz");
    if (mhz > 0) {
        snapshot.cpuCurrentMhz = mhz;
    }

    struct ProcessorPowerInformation {
        ULONG number;
        ULONG maxMhz;
        ULONG currentMhz;
        ULONG mhzLimit;
        ULONG maxIdleState;
        ULONG currentIdleState;
    };

    if (snapshot.cpuLogicalProcessors > 0) {
        QByteArray buffer(static_cast<int>(sizeof(ProcessorPowerInformation) * snapshot.cpuLogicalProcessors), 0);
        const LONG status = static_cast<LONG>(CallNtPowerInformation(ProcessorInformation,
                                                                     nullptr,
                                                                     0,
                                                                     buffer.data(),
                                                                     static_cast<ULONG>(buffer.size())));
        if (status >= 0) {
            quint32 maxMhz = 0;
            quint32 currentMhz = 0;
            const auto *info = reinterpret_cast<const ProcessorPowerInformation *>(buffer.constData());
            for (int i = 0; i < snapshot.cpuLogicalProcessors; ++i) {
                maxMhz = qMax(maxMhz, static_cast<quint32>(info[i].maxMhz));
                currentMhz = qMax(currentMhz, static_cast<quint32>(info[i].currentMhz));
            }
            if (maxMhz > 0) {
                snapshot.cpuMaxMhz = maxMhz;
            }
            if (currentMhz > 0) {
                snapshot.cpuCurrentMhz = currentMhz;
            }
        }
    }
#endif

    WmiClient wmi;
    if (!wmi.isReady()) {
        return;
    }
    const auto processors = wmi.query(QStringLiteral(
        "SELECT Name, NumberOfCores, NumberOfLogicalProcessors, CurrentClockSpeed, MaxClockSpeed, "
        "LoadPercentage, Status, ConfigManagerErrorCode FROM Win32_Processor"));
    if (processors.isEmpty()) {
        return;
    }
    const auto &row = processors.first();
    if (snapshot.cpuName.isEmpty()) {
        snapshot.cpuName = mapString(row, QStringLiteral("Name"));
    }
    snapshot.cpuCores = row.value(QStringLiteral("NumberOfCores")).toInt();
    const int logical = row.value(QStringLiteral("NumberOfLogicalProcessors")).toInt();
    if (logical > 0) {
        snapshot.cpuLogicalProcessors = logical;
    }
    const quint32 current = row.value(QStringLiteral("CurrentClockSpeed")).toUInt();
    const quint32 maxClock = row.value(QStringLiteral("MaxClockSpeed")).toUInt();
    if (maxClock > 0) {
        snapshot.cpuBaseMhz = maxClock;
        if (!snapshot.cpuMaxMhz.has_value()) {
            snapshot.cpuMaxMhz = maxClock;
        }
    }
    if (current > 0 && !snapshot.cpuCurrentMhz.has_value()) {
        snapshot.cpuCurrentMhz = current;
    }
    const int load = row.value(QStringLiteral("LoadPercentage")).toInt();
    if (row.contains(QStringLiteral("LoadPercentage")) && load >= 0) {
        snapshot.cpuLoadPercent = static_cast<quint32>(load);
    }
    snapshot.cpuStatus = mapString(row, QStringLiteral("Status"));
    if (row.contains(QStringLiteral("ConfigManagerErrorCode"))) {
        snapshot.cpuConfigErrorCode = row.value(QStringLiteral("ConfigManagerErrorCode")).toInt();
    }
}

void HardwareInfo::fillMemory(HardwareSnapshot &snapshot) const
{
#ifdef Q_OS_WIN
    MEMORYSTATUSEX memoryStatus;
    memoryStatus.dwLength = sizeof(memoryStatus);
    if (GlobalMemoryStatusEx(&memoryStatus)) {
        snapshot.ramBytes = memoryStatus.ullTotalPhys;
        snapshot.ramAvailableBytes = memoryStatus.ullAvailPhys;
        if (snapshot.ramBytes >= snapshot.ramAvailableBytes) {
            snapshot.ramUsedBytes = snapshot.ramBytes - snapshot.ramAvailableBytes;
        }
    }
#endif

    WmiClient wmi;
    if (wmi.isReady()) {
        const auto modules = wmi.query(QStringLiteral(
            "SELECT Manufacturer, PartNumber, Capacity, Speed, BankLabel, SMBIOSMemoryType FROM Win32_PhysicalMemory"));
        for (const auto &row : modules) {
            MemoryModuleSnapshot module;
            module.manufacturer = mapString(row, QStringLiteral("Manufacturer"));
            module.partNumber = mapString(row, QStringLiteral("PartNumber"));
            module.capacityBytes = mapUInt64(row, QStringLiteral("Capacity"));
            module.speedMHz = static_cast<quint32>(row.value(QStringLiteral("Speed")).toUInt());
            module.bankLabel = mapString(row, QStringLiteral("BankLabel"));
            switch (row.value(QStringLiteral("SMBIOSMemoryType")).toInt()) {
            case 20:
                module.memoryType = QStringLiteral("DDR");
                break;
            case 21:
                module.memoryType = QStringLiteral("DDR2");
                break;
            case 24:
                module.memoryType = QStringLiteral("DDR3");
                break;
            case 26:
                module.memoryType = QStringLiteral("DDR4");
                break;
            case 28:
                module.memoryType = QStringLiteral("LPDDR2");
                break;
            case 29:
                module.memoryType = QStringLiteral("LPDDR3");
                break;
            case 30:
                module.memoryType = QStringLiteral("LPDDR4");
                break;
            case 34:
                module.memoryType = QStringLiteral("DDR5");
                break;
            case 35:
                module.memoryType = QStringLiteral("LPDDR5");
                break;
            default:
                break;
            }
            if (snapshot.ramType.isEmpty() && !module.memoryType.isEmpty()) {
                snapshot.ramType = module.memoryType;
            }
            snapshot.memoryModules.push_back(module);
        }
    }

    const QString diagnostic = runHidden(
        QStringLiteral("wevtutil"),
        {QStringLiteral("qe"),
         QStringLiteral("Application"),
         QStringLiteral("/q:*[System[Provider[@Name='MemoryDiagnostics-Results']]]"),
         QStringLiteral("/c:1"),
         QStringLiteral("/rd:true"),
         QStringLiteral("/f:text")},
        8000);
    parseMemoryDiagnostic(diagnostic, snapshot);
}

void HardwareInfo::fillGpu(HardwareSnapshot &snapshot) const
{
#ifdef Q_OS_WIN
    IDXGIFactory1 *factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void **>(&factory))) && factory != nullptr) {
        for (UINT i = 0;; ++i) {
            IDXGIAdapter1 *adapter = nullptr;
            if (factory->EnumAdapters1(i, &adapter) == DXGI_ERROR_NOT_FOUND) {
                break;
            }
            if (adapter == nullptr) {
                continue;
            }
            DXGI_ADAPTER_DESC1 description;
            ZeroMemory(&description, sizeof(description));
            if (SUCCEEDED(adapter->GetDesc1(&description))) {
                GpuAdapterSnapshot gpu;
                gpu.name = QString::fromWCharArray(description.Description).trimmed();
                switch (description.VendorId) {
                case 0x10DE:
                    gpu.vendor = QStringLiteral("NVIDIA");
                    break;
                case 0x1002:
                    gpu.vendor = QStringLiteral("AMD");
                    break;
                case 0x8086:
                    gpu.vendor = QStringLiteral("Intel");
                    break;
                default:
                    gpu.vendor = QStringLiteral("0x%1").arg(description.VendorId, 4, 16, QLatin1Char('0'));
                    break;
                }
                gpu.dedicatedVideoMemory = description.DedicatedVideoMemory;
                gpu.sharedSystemMemory = description.SharedSystemMemory;
                gpu.software = (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
                gpu.fromDxgi = true;
                if (!gpu.software) {
                    snapshot.gpus.push_back(gpu);
                }
            }
            adapter->Release();
        }
        factory->Release();
    }
#endif

    WmiClient wmi;
    if (!wmi.isReady()) {
        if (!snapshot.gpus.isEmpty()) {
            snapshot.gpuName = snapshot.gpus.first().name;
            snapshot.gpuMemoryBytes = snapshot.gpus.first().dedicatedVideoMemory;
        }
        return;
    }

    const auto controllers = wmi.query(QStringLiteral(
        "SELECT Name, DriverVersion, DriverDate, AdapterRAM, Status, ConfigManagerErrorCode, PNPDeviceID "
        "FROM Win32_VideoController"));
    for (const auto &row : controllers) {
        const QString name = mapString(row, QStringLiteral("Name"));
        if (name.contains(QStringLiteral("Basic Render"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Microsoft Basic"), Qt::CaseInsensitive)) {
            continue;
        }
        GpuAdapterSnapshot *target = nullptr;
        for (GpuAdapterSnapshot &gpu : snapshot.gpus) {
            if (gpu.name.compare(name, Qt::CaseInsensitive) == 0
                || gpu.name.contains(name, Qt::CaseInsensitive)
                || name.contains(gpu.name, Qt::CaseInsensitive)) {
                target = &gpu;
                break;
            }
        }
        GpuAdapterSnapshot local;
        if (target == nullptr) {
            local.name = name;
            snapshot.gpus.push_back(local);
            target = &snapshot.gpus.last();
        }
        target->driver = mapString(row, QStringLiteral("DriverVersion"));
        target->driverDate = formatCimDate(mapString(row, QStringLiteral("DriverDate")));
        target->status = mapString(row, QStringLiteral("Status"));
        if (row.contains(QStringLiteral("ConfigManagerErrorCode"))) {
            target->configErrorCode = row.value(QStringLiteral("ConfigManagerErrorCode")).toInt();
        }
        const quint64 wmiRam = mapUInt64(row, QStringLiteral("AdapterRAM"));
        if (target->dedicatedVideoMemory == 0 && wmiRam > 0 && wmiRam < 0xFFFF0000ULL) {
            target->dedicatedVideoMemory = wmiRam;
        }
    }

    if (!snapshot.gpus.isEmpty()) {
        snapshot.gpuName = snapshot.gpus.first().name;
        snapshot.gpuDriver = snapshot.gpus.first().driver;
        snapshot.gpuMemoryBytes = snapshot.gpus.first().dedicatedVideoMemory;
    }
}

void HardwareInfo::fillStorage(HardwareSnapshot &snapshot) const
{
    WmiClient wmi;
    if (wmi.isReady()) {
        const auto disks = wmi.query(QStringLiteral(
            "SELECT Index, Model, SerialNumber, InterfaceType, Size, MediaType, Status, PNPDeviceID "
            "FROM Win32_DiskDrive"));
        for (const auto &row : disks) {
            DiskSnapshot disk;
            disk.model = mapString(row, QStringLiteral("Model"));
            disk.serial = mapString(row, QStringLiteral("SerialNumber"));
            disk.interfaceType = mapString(row, QStringLiteral("InterfaceType"));
            disk.mediaType = mapString(row, QStringLiteral("MediaType"));
            disk.deviceStatus = mapString(row, QStringLiteral("Status"));
            disk.sizeBytes = mapUInt64(row, QStringLiteral("Size"));
#ifdef Q_OS_WIN
            disk.physicalIndex = row.value(QStringLiteral("Index")).toInt();
            const auto penalty = seekPenaltyIsHdd(disk.physicalIndex);
            if (penalty.has_value()) {
                disk.mediaKind = *penalty ? QStringLiteral("HDD") : QStringLiteral("SSD");
            }
#endif
            if (disk.busType.isEmpty()
                && disk.model.contains(QStringLiteral("NVMe"), Qt::CaseInsensitive)) {
                disk.busType = QStringLiteral("NVMe");
                if (disk.mediaKind.isEmpty()) {
                    disk.mediaKind = QStringLiteral("SSD");
                }
            }
            snapshot.disks.push_back(disk);
        }

        const auto volumes = wmi.query(QStringLiteral(
            "SELECT DeviceID, FileSystem, Size, FreeSpace, DriveType FROM Win32_LogicalDisk WHERE DriveType=3"));
        for (const auto &row : volumes) {
            VolumeSnapshot volume;
            volume.letter = mapString(row, QStringLiteral("DeviceID"));
            volume.fileSystem = mapString(row, QStringLiteral("FileSystem"));
            volume.sizeBytes = mapUInt64(row, QStringLiteral("Size"));
            volume.freeBytes = mapUInt64(row, QStringLiteral("FreeSpace"));
            snapshot.volumes.push_back(volume);
        }

        const auto physical = wmi.query(QStringLiteral(
            "SELECT FriendlyName, SerialNumber, Size, MediaType, BusType, HealthStatus, Wear "
            "FROM MSFT_PhysicalDisk"),
                                        QStringLiteral("ROOT\\Microsoft\\Windows\\Storage"));
        for (const auto &row : physical) {
            const QString serial = mapString(row, QStringLiteral("SerialNumber"));
            const QString name = mapString(row, QStringLiteral("FriendlyName"));
            const quint64 size = mapUInt64(row, QStringLiteral("Size"));
            DiskSnapshot *target = nullptr;
            for (DiskSnapshot &disk : snapshot.disks) {
                if (!serial.isEmpty() && disk.serial.compare(serial, Qt::CaseInsensitive) == 0) {
                    target = &disk;
                    break;
                }
                if (!name.isEmpty() && disk.model.contains(name, Qt::CaseInsensitive)) {
                    target = &disk;
                    break;
                }
                if (size > 0 && disk.sizeBytes > 0
                    && qAbs(static_cast<qint64>(disk.sizeBytes) - static_cast<qint64>(size)) < 64 * 1024 * 1024) {
                    target = &disk;
                    break;
                }
            }
            DiskSnapshot local;
            if (target == nullptr) {
                local.model = name;
                local.serial = serial;
                local.sizeBytes = size;
                snapshot.disks.push_back(local);
                target = &snapshot.disks.last();
            }
            const int mediaType = row.value(QStringLiteral("MediaType")).toInt();
            const QString kind = mediaKindFromType(mediaType);
            if (!kind.isEmpty()) {
                target->mediaKind = kind;
            }
            const QString bus = busTypeName(row.value(QStringLiteral("BusType")).toInt());
            if (!bus.isEmpty()) {
                target->busType = bus;
            }
            const QVariant healthValue = row.value(QStringLiteral("HealthStatus"));
            if (healthValue.isValid() && !healthValue.toString().isEmpty()) {
                int mapped = 0;
                const QString healthString = healthValue.toString();
                if (healthString.compare(QStringLiteral("Healthy"), Qt::CaseInsensitive) == 0) {
                    mapped = 1;
                } else if (healthString.compare(QStringLiteral("Warning"), Qt::CaseInsensitive) == 0) {
                    mapped = 2;
                } else if (healthString.compare(QStringLiteral("Unhealthy"), Qt::CaseInsensitive) == 0) {
                    mapped = 3;
                } else {
                    switch (healthValue.toInt()) {
                    case 0:
                        mapped = 1;
                        break;
                    case 1:
                        mapped = 2;
                        break;
                    case 2:
                        mapped = 3;
                        break;
                    default:
                        break;
                    }
                }
                if (mapped > 0) {
                    target->storageHealth = mapped;
                    target->healthText = storageHealthText(mapped);
                    target->healthSource = QStringLiteral(
                        "WMI ROOT\\Microsoft\\Windows\\Storage MSFT_PhysicalDisk.HealthStatus "
                        "(CIM 0=Healthy, 1=Warning, 2=Unhealthy)");
                }
            }
            target->operationalStatus = mapString(row, QStringLiteral("OperationalStatus"));
            const QVariant wearValue = row.value(QStringLiteral("Wear"));
            if (wearValue.isValid() && !wearValue.toString().trimmed().isEmpty()) {
                target->wearPercent = wearValue.toUInt();
            }
        }

        const auto predict = wmi.query(QStringLiteral("SELECT InstanceName, PredictFailure, Reason FROM MSStorageDriver_FailurePredictStatus"),
                                       QStringLiteral("ROOT\\WMI"));
        if (predict.size() == 1 && snapshot.disks.size() == 1) {
            snapshot.disks.first().predictFailure = predict.first().value(QStringLiteral("PredictFailure")).toBool();
        } else {
            for (int i = 0; i < predict.size() && i < snapshot.disks.size(); ++i) {
                snapshot.disks[i].predictFailure = predict[i].value(QStringLiteral("PredictFailure")).toBool();
            }
        }

        const auto smartData = wmi.query(QStringLiteral("SELECT VendorSpecific FROM MSStorageDriver_FailurePredictData"),
                                         QStringLiteral("ROOT\\WMI"));
        for (int i = 0; i < smartData.size() && i < snapshot.disks.size(); ++i) {
            const QByteArray raw = smartData[i].value(QStringLiteral("VendorSpecific")).toByteArray();
            parseAtaSmart(raw, snapshot.disks[i]);
        }

#ifdef Q_OS_WIN
        for (DiskSnapshot &disk : snapshot.disks) {
            if (disk.physicalIndex < 0) {
                continue;
            }
            const bool nvme = disk.busType.compare(QStringLiteral("NVMe"), Qt::CaseInsensitive) == 0
                || disk.model.contains(QStringLiteral("NVMe"), Qt::CaseInsensitive);
            if (nvme) {
                readNvmeSmartIoctl(disk.physicalIndex, disk);
            }
            if (disk.smartNotes.isEmpty()) {
                readAtaSmartIoctl(disk.physicalIndex, disk);
            }
        }

        const auto driveParts = wmi.query(QStringLiteral("SELECT Antecedent, Dependent FROM Win32_DiskDriveToDiskPartition"));
        const auto logicalParts = wmi.query(QStringLiteral("SELECT Antecedent, Dependent FROM Win32_LogicalDiskToPartition"));
        QMap<QString, QStringList> partitionToLetters;
        for (const auto &row : logicalParts) {
            const QString partition = mapString(row, QStringLiteral("Antecedent"));
            const QString letter = wmiObjectId(mapString(row, QStringLiteral("Dependent")), QStringLiteral("DeviceID"));
            if (!letter.isEmpty()) {
                partitionToLetters[partition] << letter;
            }
        }
        for (const auto &row : driveParts) {
            const QString drivePath = mapString(row, QStringLiteral("Antecedent"));
            const QString partition = mapString(row, QStringLiteral("Dependent"));
            int driveIndex = -1;
            const QRegularExpression driveRx(QStringLiteral("PHYSICALDRIVE(\\d+)"),
                                             QRegularExpression::CaseInsensitiveOption);
            const auto driveMatch = driveRx.match(drivePath);
            if (driveMatch.hasMatch()) {
                driveIndex = driveMatch.captured(1).toInt();
            }
            for (DiskSnapshot &disk : snapshot.disks) {
                if (disk.physicalIndex == driveIndex) {
                    disk.volumeLetters.append(partitionToLetters.value(partition));
                }
            }
        }
#endif
    }

    for (DiskSnapshot &disk : snapshot.disks) {
        quint64 free = 0;
        bool any = false;
        for (const QString &letter : disk.volumeLetters) {
            for (const VolumeSnapshot &volume : snapshot.volumes) {
                if (volume.letter.compare(letter, Qt::CaseInsensitive) == 0) {
                    free += volume.freeBytes;
                    any = true;
                }
            }
        }
        if (any) {
            disk.freeBytes = free;
        }
    }
    if (snapshot.disks.size() == 1 && !snapshot.disks.first().freeBytes.has_value()) {
        quint64 totalFree = 0;
        for (const VolumeSnapshot &volume : snapshot.volumes) {
            totalFree += volume.freeBytes;
        }
        if (totalFree > 0) {
            snapshot.disks.first().freeBytes = totalFree;
        }
    }

    if (snapshot.disks.isEmpty()) {
        snapshot.notes << I18n::t("The list of drives has not been received.");
    }
}

void HardwareInfo::fillBattery(HardwareSnapshot &snapshot) const
{
#ifdef Q_OS_WIN
    SYSTEM_POWER_STATUS powerStatus;
    if (GetSystemPowerStatus(&powerStatus)) {
        snapshot.battery.present = powerStatus.BatteryFlag != 128 && powerStatus.BatteryFlag != 255;
        if (powerStatus.BatteryLifePercent != 255) {
            snapshot.battery.chargePercent = static_cast<int>(powerStatus.BatteryLifePercent);
        }
        snapshot.battery.onAcPower = powerStatus.ACLineStatus == 1;
        snapshot.battery.charging = (powerStatus.BatteryFlag & 8) != 0;
    }
#endif

    WmiClient wmi;
    if (wmi.isReady()) {
        const auto batteries = wmi.query(QStringLiteral(
            "SELECT Name, Chemistry, EstimatedChargeRemaining, BatteryStatus FROM Win32_Battery"));
        if (!batteries.isEmpty()) {
            snapshot.battery.present = true;
            snapshot.battery.name = mapString(batteries.first(), QStringLiteral("Name"));
            snapshot.battery.chemistry = mapString(batteries.first(), QStringLiteral("Chemistry"));
            if (!snapshot.battery.chargePercent.has_value()) {
                const int charge = batteries.first().value(QStringLiteral("EstimatedChargeRemaining")).toInt();
                if (charge > 0) {
                    snapshot.battery.chargePercent = charge;
                }
            }
        }

        const auto staticData = wmi.query(QStringLiteral("SELECT DesignedCapacity FROM BatteryStaticData"),
                                          QStringLiteral("ROOT\\WMI"));
        if (!staticData.isEmpty()) {
            const quint32 designed = staticData.first().value(QStringLiteral("DesignedCapacity")).toUInt();
            if (designed > 0) {
                snapshot.battery.designCapacityMWh = designed;
                snapshot.battery.designCapacitySource = QStringLiteral("WMI ROOT\\WMI BatteryStaticData.DesignedCapacity");
                snapshot.battery.capacitySource = QStringLiteral("WMI BatteryStaticData");
            }
        }

        const auto fullCharge = wmi.query(QStringLiteral("SELECT FullChargedCapacity FROM BatteryFullChargedCapacity"),
                                          QStringLiteral("ROOT\\WMI"));
        if (!fullCharge.isEmpty()) {
            const quint32 full = fullCharge.first().value(QStringLiteral("FullChargedCapacity")).toUInt();
            if (full > 0) {
                snapshot.battery.fullChargeCapacityMWh = full;
                snapshot.battery.fullChargeCapacitySource = QStringLiteral("WMI ROOT\\WMI BatteryFullChargedCapacity.FullChargedCapacity");
                if (snapshot.battery.capacitySource.isEmpty()) {
                    snapshot.battery.capacitySource = QStringLiteral("WMI BatteryFullChargedCapacity");
                }
            }
        }

        const auto cycles = wmi.query(QStringLiteral("SELECT CycleCount FROM BatteryCycleCount"),
                                      QStringLiteral("ROOT\\WMI"));
        if (!cycles.isEmpty()) {
            const quint32 cycleCount = cycles.first().value(QStringLiteral("CycleCount")).toUInt();
            if (cycleCount > 0) {
                snapshot.battery.cycleCount = cycleCount;
                snapshot.battery.cycleCountSource = QStringLiteral("WMI ROOT\\WMI BatteryCycleCount.CycleCount");
            }
        }
    }

    if (true) {
        const QString reportPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
            + QStringLiteral("/LaptopCheck-battery-report.html");
        runHidden(QStringLiteral("powercfg"),
                  {QStringLiteral("/batteryreport"), QStringLiteral("/output"), reportPath, QStringLiteral("/duration"), QStringLiteral("1")},
                  20000);
        QFile file(reportPath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString html = QString::fromUtf8(file.readAll());
            parseBatteryReport(html, snapshot.battery);
        }
    }

    detectChargeLimit(snapshot.battery, wmi);
    overlayUserReportedChargeLimit(snapshot.battery);
    applyBatteryHealth(snapshot.battery);

    if (!snapshot.battery.present) {
        snapshot.battery.statusText = I18n::t("The system does not report on the battery.");
    } else if (snapshot.battery.charging.value_or(false)) {
        snapshot.battery.statusText = I18n::t("The battery is charging.");
    } else if (snapshot.battery.onAcPower.value_or(false)) {
        snapshot.battery.statusText = I18n::t("Mains supply");
    } else {
        snapshot.battery.statusText = I18n::t("Battery power.");
    }
}

void HardwareInfo::fillDisplaysNative(HardwareSnapshot &snapshot) const
{
#ifdef Q_OS_WIN
    const auto previousDpi = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    DISPLAY_DEVICEW device;
    ZeroMemory(&device, sizeof(device));
    device.cb = sizeof(device);
    for (DWORD index = 0; EnumDisplayDevicesW(nullptr, index, &device, 0); ++index) {
        if ((device.StateFlags & DISPLAY_DEVICE_ACTIVE) == 0) {
            continue;
        }
        DEVMODEW mode;
        ZeroMemory(&mode, sizeof(mode));
        mode.dmSize = sizeof(mode);
        if (!EnumDisplaySettingsW(device.DeviceName, ENUM_CURRENT_SETTINGS, &mode)) {
            continue;
        }
        DisplaySnapshot display;
        DISPLAY_DEVICEW monitor;
        ZeroMemory(&monitor, sizeof(monitor));
        monitor.cb = sizeof(monitor);
        QString monitorName;
        if (EnumDisplayDevicesW(device.DeviceName, 0, &monitor, 0)) {
            monitorName = QString::fromWCharArray(monitor.DeviceString).trimmed();
        }
        const QString adapterName = QString::fromWCharArray(device.DeviceString).trimmed();
        if (!monitorName.isEmpty()
            && !monitorName.contains(QStringLiteral("Generic PnP Monitor"), Qt::CaseInsensitive)
            && monitorName.compare(adapterName, Qt::CaseInsensitive) != 0) {
            display.name = monitorName;
        } else if ((device.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) != 0) {
            display.name = I18n::t("Built-in screen");
        } else {
            display.name = I18n::t("Screen");
        }
        display.width = static_cast<int>(mode.dmPelsWidth);
        display.height = static_cast<int>(mode.dmPelsHeight);
        display.refreshHz = static_cast<double>(mode.dmDisplayFrequency);
        snapshot.displays.push_back(display);
        ZeroMemory(&device, sizeof(device));
        device.cb = sizeof(device);
    }
    if (previousDpi != nullptr) {
        SetThreadDpiAwarenessContext(previousDpi);
    }
#endif
}

void HardwareInfo::fillNetwork(HardwareSnapshot &snapshot) const
{
    WmiClient wmi;
    if (!wmi.isReady()) {
        return;
    }
    const auto adapters = wmi.query(QStringLiteral(
        "SELECT Name, NetEnabled, NetConnectionStatus, NetConnectionID, AdapterType, MACAddress, "
        "PhysicalAdapter, ConfigManagerErrorCode, Status, PNPDeviceID FROM Win32_NetworkAdapter"));
    for (const auto &row : adapters) {
        const QString name = mapString(row, QStringLiteral("Name"));
        if (name.isEmpty() || name.contains(QStringLiteral("WAN Miniport"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Virtual"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Bluetooth"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Kernel Debug"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Wintun"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("tun2"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Hyper-V"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("TAP-Windows"), Qt::CaseInsensitive)) {
            continue;
        }
        const bool physical = row.value(QStringLiteral("PhysicalAdapter")).toInt() != 0
            || row.value(QStringLiteral("PhysicalAdapter")).toBool();
        if (!physical && mapString(row, QStringLiteral("MACAddress")).isEmpty()) {
            continue;
        }
        NetworkAdapterSnapshot adapter;
        adapter.name = name;
        adapter.netConnectionId = mapString(row, QStringLiteral("NetConnectionID"));
        adapter.mac = mapString(row, QStringLiteral("MACAddress"));
        adapter.status = mapString(row, QStringLiteral("Status"));
        adapter.enabled = row.value(QStringLiteral("NetEnabled")).toInt() != 0
            || row.value(QStringLiteral("NetEnabled")).toBool();
        adapter.physical = physical;
        if (row.contains(QStringLiteral("ConfigManagerErrorCode"))) {
            adapter.configErrorCode = row.value(QStringLiteral("ConfigManagerErrorCode")).toInt();
        }
        const QString lower = name.toLower() + adapter.netConnectionId.toLower();
        if (lower.contains(QStringLiteral("wi-fi")) || lower.contains(QStringLiteral("wifi"))
            || lower.contains(QStringLiteral("wireless")) || lower.contains(QStringLiteral("802.11"))) {
            adapter.adapterKind = QStringLiteral("Wi-Fi");
        } else if (lower.contains(QStringLiteral("ethernet")) || lower.contains(QStringLiteral("gigabit"))
                   || lower.contains(QStringLiteral("realtek")) || lower.contains(QStringLiteral("lan"))) {
            adapter.adapterKind = QStringLiteral("Ethernet");
        } else {
            adapter.adapterKind = mapString(row, QStringLiteral("AdapterType"));
        }
        switch (row.value(QStringLiteral("NetConnectionStatus")).toInt()) {
        case 2:
            adapter.connectionText = I18n::t("Connected");
            break;
        case 7:
            adapter.connectionText = I18n::t("environment disabled");
            break;
        case 0:
            adapter.connectionText = I18n::t("disabled");
            break;
        default:
            adapter.connectionText = I18n::t("Status 1")
                                         .arg(row.value(QStringLiteral("NetConnectionStatus")).toInt());
            break;
        }
        snapshot.networks.push_back(adapter);
    }
}

void HardwareInfo::fillAudio(HardwareSnapshot &snapshot) const
{
    WmiClient wmi;
    if (!wmi.isReady()) {
        return;
    }
    const auto devices = wmi.query(QStringLiteral(
        "SELECT Name, Status, PNPDeviceID, ConfigManagerErrorCode FROM Win32_SoundDevice"));
    for (const auto &row : devices) {
        AudioDeviceSnapshot device;
        device.name = mapString(row, QStringLiteral("Name"));
        device.status = mapString(row, QStringLiteral("Status"));
        device.pnpId = mapString(row, QStringLiteral("PNPDeviceID"));
        if (row.contains(QStringLiteral("ConfigManagerErrorCode"))) {
            device.configErrorCode = row.value(QStringLiteral("ConfigManagerErrorCode")).toInt();
        }
        if (!device.name.isEmpty()
            && !device.name.contains(QStringLiteral("Virtual"), Qt::CaseInsensitive)
            && !device.name.contains(QStringLiteral("Broadcast"), Qt::CaseInsensitive)
            && !device.name.contains(QStringLiteral("Mirroring"), Qt::CaseInsensitive)
            && !device.name.contains(QStringLiteral("Easy Surround"), Qt::CaseInsensitive)
            && !device.name.contains(I18n::t("stream services"), Qt::CaseInsensitive)
            && !device.name.contains(QStringLiteral("Wavetable"), Qt::CaseInsensitive)) {
            snapshot.audioDevices.push_back(device);
        }
    }

    const auto cameras = wmi.query(QStringLiteral(
        "SELECT Name, PNPClass, Status FROM Win32_PnPEntity WHERE PNPClass = 'Camera'"));
    for (const auto &row : cameras) {
        const QString name = mapString(row, QStringLiteral("Name"));
        if (!name.isEmpty()) {
            snapshot.imagingDevices << name;
        }
    }
    const auto images = wmi.query(QStringLiteral(
        "SELECT Name, PNPClass, Status FROM Win32_PnPEntity WHERE PNPClass = 'Image'"));
    for (const auto &row : images) {
        const QString name = mapString(row, QStringLiteral("Name"));
        if (!name.isEmpty() && !snapshot.imagingDevices.contains(name)) {
            snapshot.imagingDevices << name;
        }
    }
}

void HardwareInfo::fillPeripherals(HardwareSnapshot &snapshot) const
{
    PnpEnumerator::fill(snapshot);

    const auto sameDevice = [](const QString &a, const QString &b) {
        return !a.isEmpty() && a.compare(b, Qt::CaseInsensitive) == 0;
    };
    for (const QCameraDevice &camera : QMediaDevices::videoInputs()) {
        const QString name = camera.description().trimmed();
        if (name.isEmpty()) {
            continue;
        }
        bool exists = false;
        for (const EnumeratedDevice &item : snapshot.cameras) {
            if (sameDevice(item.name, name)) {
                exists = true;
                break;
            }
        }
        if (exists) {
            continue;
        }
        EnumeratedDevice device;
        device.name = name;
        device.kind = QStringLiteral("camera");
        device.source = QStringLiteral("Media Foundation / QMediaDevices");
        snapshot.cameras.push_back(device);
    }
    auto addEndpoint = [&](const QAudioDevice &device, bool capture) {
        const QString name = device.description().trimmed();
        if (name.isEmpty()
            || name.contains(QStringLiteral("Virtual"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Broadcast"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Mirroring"), Qt::CaseInsensitive)
            || name.contains(QStringLiteral("Wavetable"), Qt::CaseInsensitive)
            || name.contains(I18n::t("stream services"), Qt::CaseInsensitive)) {
            return;
        }
        for (const AudioEndpointSnapshot &item : snapshot.audioEndpoints) {
            if (sameDevice(item.name, name) && item.capture == capture) {
                return;
            }
        }
        AudioEndpointSnapshot endpoint;
        endpoint.name = name;
        endpoint.capture = capture;
        endpoint.formFactor = capture ? QStringLiteral("Microphone") : QStringLiteral("Speakers");
        endpoint.source = QStringLiteral("Media Foundation / QMediaDevices");
        snapshot.audioEndpoints.push_back(endpoint);
    };
    for (const QAudioDevice &input : QMediaDevices::audioInputs()) {
        addEndpoint(input, true);
    }
    for (const QAudioDevice &output : QMediaDevices::audioOutputs()) {
        addEndpoint(output, false);
    }
}

void HardwareInfo::fillThermal(HardwareSnapshot &snapshot) const
{
    WmiClient wmi;
    if (!wmi.isReady()) {
        return;
    }
    const auto zones = wmi.query(QStringLiteral("SELECT CurrentTemperature, InstanceName FROM MSAcpi_ThermalZoneTemperature"),
                                 QStringLiteral("ROOT\\WMI"));
    double hottest = 0;
    for (const auto &row : zones) {
        ThermalZoneSnapshot zone;
        zone.name = mapString(row, QStringLiteral("InstanceName"));
        const quint32 tenthsKelvin = row.value(QStringLiteral("CurrentTemperature")).toUInt();
        if (tenthsKelvin > 0) {
            const double celsius = (static_cast<double>(tenthsKelvin) / 10.0) - 273.15;
            if (celsius > -20 && celsius < 150) {
                zone.temperatureC = celsius;
                hottest = qMax(hottest, celsius);
            }
        }
        snapshot.thermals.push_back(zone);
    }
    if (hottest > 0) {
        snapshot.cpuTemperatureC = hottest;
    }
}

void HardwareInfo::fillWindowsHealth(HardwareSnapshot &snapshot) const
{
    WmiClient wmi;
    if (wmi.isReady()) {
        const auto errors = wmi.query(QStringLiteral(
            "SELECT Name, PNPClass, ConfigManagerErrorCode, Present FROM Win32_PnPEntity WHERE ConfigManagerErrorCode != 0"));
        int count = 0;
        for (const auto &row : errors) {
            PnpErrorSnapshot error;
            error.name = mapString(row, QStringLiteral("Name"));
            error.pnpClass = mapString(row, QStringLiteral("PNPClass"));
            error.configErrorCode = row.value(QStringLiteral("ConfigManagerErrorCode")).toInt();
            if (error.name.trimmed().isEmpty() || error.configErrorCode == 0) {
                continue;
            }
            if (row.contains(QStringLiteral("Present")) && !row.value(QStringLiteral("Present")).toBool()
                && row.value(QStringLiteral("Present")).toInt() == 0) {
                continue;
            }
            if (error.configErrorCode == 28 || error.configErrorCode == 45) {
                continue;
            }
            snapshot.pnpErrors.push_back(error);
            if (++count >= 12) {
                break;
            }
        }
    }

    const QString text = runHidden(
        QStringLiteral("wevtutil"),
        {QStringLiteral("qe"),
         QStringLiteral("System"),
         QStringLiteral("/q:*[System[(EventID=41 or EventID=6008 or EventID=1001)]]"),
         QStringLiteral("/c:20"),
         QStringLiteral("/f:text"),
         QStringLiteral("/rd:true")},
        12000);
    if (text.trimmed().isEmpty()) {
        return;
    }
    const QStringList blocks = text.split(QStringLiteral("Event["), Qt::SkipEmptyParts);
    for (const QString &block : blocks) {
        const QString snippet = block.simplified().left(220);
        if (snippet.contains(QStringLiteral("EventID")) || snippet.contains(QStringLiteral("Kernel-Power"))
            || snippet.contains(QStringLiteral("Bugcheck")) || snippet.contains(QStringLiteral("6008"))) {
            snapshot.recentCriticalEvents << snippet;
        }
        if (snippet.contains(QStringLiteral("EventID: 41"))
            || snippet.contains(QStringLiteral("EventID: 6008"))
            || snippet.contains(QStringLiteral("Event ID: 41"))
            || snippet.contains(QStringLiteral("Event ID: 6008"))) {
            ++snapshot.unexpectedShutdowns;
        }
    }
    if (snapshot.unexpectedShutdowns == 0) {
        snapshot.unexpectedShutdowns = text.count(QStringLiteral("EventID: 41"))
            + text.count(QStringLiteral("EventID: 6008"));
    }
}

} // namespace lc

