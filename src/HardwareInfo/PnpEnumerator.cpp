#include "HardwareInfo/PnpEnumerator.h"
#include "HardwareInfo/WmiClient.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <initguid.h>
#include <setupapi.h>
#include <devguid.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propsys.h>
#include "i18n/I18n.h"
#endif

namespace lc {
namespace {

QString collapse(QString value)
{
    value = value.toLower().trimmed();
    while (value.contains(QStringLiteral("  "))) {
        value.replace(QStringLiteral("  "), QStringLiteral(" "));
    }
    return value;
}

bool sameName(const QString &a, const QString &b)
{
    return !a.isEmpty() && collapse(a) == collapse(b);
}

bool alreadyHas(const QVector<EnumeratedDevice> &list, const EnumeratedDevice &device)
{
    for (const EnumeratedDevice &item : list) {
        if (!device.pnpId.isEmpty() && item.pnpId.compare(device.pnpId, Qt::CaseInsensitive) == 0) {
            return true;
        }
        if (sameName(item.name, device.name)) {
            return true;
        }
    }
    return false;
}

void addUnique(QVector<EnumeratedDevice> &list, EnumeratedDevice device)
{
    if (device.name.trimmed().isEmpty()) {
        return;
    }
    if (alreadyHas(list, device)) {
        return;
    }
    list.push_back(std::move(device));
}

bool looksSoftwareNoise(const QString &name, const QString &pnpClass)
{
    const QString n = collapse(name);
    const QString c = pnpClass.toLower();
    if (c == QStringLiteral("softwaredevice") || c == QStringLiteral("softwarecomponent")
        || c == QStringLiteral("computer") || c == QStringLiteral("volume")
        || c == QStringLiteral("volumesnapshot") || c == QStringLiteral("printqueue")
        || c == QStringLiteral("firmware") || c == QStringLiteral("debugger")
        || c == QStringLiteral("wpd") || c == QStringLiteral("processor")
        || c == QStringLiteral("display") || c == QStringLiteral("diskdrive")
        || c == QStringLiteral("hdc") || c == QStringLiteral("scsiadapter")
        || c == QStringLiteral("battery") || c == QStringLiteral("monitor")) {
        return true;
    }
    return n.contains(QStringLiteral("root enumerated"))
        || n.contains(QStringLiteral("generic software"))
        || n.contains(QStringLiteral("microsoft gs wavetable"))
        || n.contains(QStringLiteral("virtual"));
}

bool looksSoftwareAudio(const QString &name)
{
    const QString n = collapse(name);
    return n.contains(QStringLiteral("virtual"))
        || n.contains(QStringLiteral("broadcast"))
        || n.contains(QStringLiteral("mirroring"))
        || n.contains(QStringLiteral("easy surround"))
        || n.contains(QStringLiteral("wavetable"))
        || n.contains(QStringLiteral("steam streaming"))
        || n.contains(QStringLiteral("microsoft streaming"))
        || n.contains(I18n::t("stream services"))
        || n.contains(QStringLiteral("stream services"));
}

bool isGenericKeyboardName(const QString &name)
{
    const QString n = collapse(name);
    return n.contains(QStringLiteral("hid keyboard device"))
        || n.contains(QStringLiteral("standard ps/2 keyboard"))
        || n.contains(QStringLiteral("hid-compliant keyboard"))
        || n.contains(QStringLiteral("pc/at enhanced"))
        || n.contains(I18n::t("HID keyboard"))
        || n.contains(I18n::t("Standard PS/2 keyboard"))
        || n.contains(I18n::t("HID-compatible keyboard"));
}

bool isGenericMouseName(const QString &name)
{
    const QString n = collapse(name);
    return n.contains(QStringLiteral("hid-compliant mouse"))
        || n.contains(I18n::t("HID-compatible mouse"));
}

bool isUsbNoiseName(const QString &name)
{
    const QString n = collapse(name);
    return n.contains(QStringLiteral("root hub"))
        || n.contains(QStringLiteral("usb hub"))
        || n.contains(QStringLiteral("usb composite"))
        || n.contains(QStringLiteral("usb input device"))
        || n.contains(I18n::t("root USB"))
        || n.contains(I18n::t("USB Hub"))
        || n.contains(I18n::t("USB Hub"))
        || n.contains(I18n::t("composite USB"))
        || n.contains(QStringLiteral("dfu"));
}

#ifdef Q_OS_WIN
QString setupProperty(HDEVINFO set, SP_DEVINFO_DATA *info, DWORD property)
{
    wchar_t buffer[1024];
    DWORD size = 0;
    DWORD type = 0;
    if (!SetupDiGetDeviceRegistryPropertyW(set, info, property, &type,
                                           reinterpret_cast<PBYTE>(buffer), sizeof(buffer), &size)) {
        return {};
    }
    return QString::fromWCharArray(buffer).trimmed();
}

QString instanceId(HDEVINFO set, SP_DEVINFO_DATA *info)
{
    wchar_t buffer[512];
    if (!SetupDiGetDeviceInstanceIdW(set, info, buffer, 512, nullptr)) {
        return {};
    }
    return QString::fromWCharArray(buffer).trimmed();
}

QString classify(const EnumeratedDevice &device)
{
    const QString c = device.pnpClass.toLower();
    const QString n = collapse(device.name + QLatin1Char(' ') + device.description);
    if (c == QStringLiteral("keyboard")) {
        return QStringLiteral("keyboard");
    }
    if (c == QStringLiteral("mouse")) {
        if (n.contains(QStringLiteral("touchpad")) || n.contains(QStringLiteral("synaptics"))
            || n.contains(QStringLiteral("elan")) || n.contains(QStringLiteral("precision touch"))
            || n.contains(QStringLiteral("clickpad"))) {
            return QStringLiteral("touchpad");
        }
        return QStringLiteral("mouse");
    }
    if (c == QStringLiteral("hidclass")) {
        if (n.contains(QStringLiteral("touchpad")) || n.contains(QStringLiteral("synaptics"))
            || n.contains(QStringLiteral("elan")) || n.contains(QStringLiteral("clickpad"))
            || n.contains(QStringLiteral("i2c hid"))) {
            return QStringLiteral("touchpad");
        }
        return {};
    }
    if (c == QStringLiteral("camera")
        || (c == QStringLiteral("image") && !n.contains(QStringLiteral("scan")))) {
        return QStringLiteral("camera");
    }
    if (c == QStringLiteral("media")) {
        if (looksSoftwareAudio(device.name)) {
            return {};
        }
        return QStringLiteral("audio_controller");
    }
    if (c == QStringLiteral("bluetooth")
        || n.contains(QStringLiteral("bluetooth adapter"))
        || n.contains(QStringLiteral("bluetooth radio"))
        || n.contains(QStringLiteral("wireless bluetooth"))
        || (n.contains(QStringLiteral("bluetooth"))
            && (n.contains(QStringLiteral("adapter")) || n.contains(QStringLiteral("radio"))
                || n.contains(QStringLiteral("enumerator"))))) {
        return QStringLiteral("bluetooth");
    }
    if (c == QStringLiteral("usb")) {
        if (n.contains(QStringLiteral("host controller")) || n.contains(QStringLiteral("xhci"))
            || n.contains(QStringLiteral("ehci")) || n.contains(QStringLiteral("usb controller"))) {
            return QStringLiteral("usb_controller");
        }
        if (isUsbNoiseName(device.name) || isUsbNoiseName(device.description)) {
            return {};
        }
        return QStringLiteral("usb_device");
    }
    if (c == QStringLiteral("usbdevice")) {
        if (isUsbNoiseName(device.name) || isUsbNoiseName(device.description) || n.contains(QStringLiteral("hub"))) {
            return {};
        }
        return QStringLiteral("usb_device");
    }
    if (c == QStringLiteral("cdrom")) {
        return QStringLiteral("optical");
    }
    if (c == QStringLiteral("biometric") || n.contains(QStringLiteral("fingerprint"))
        || n.contains(QStringLiteral("goodix")) || n.contains(QStringLiteral("validity"))) {
        return QStringLiteral("fingerprint");
    }
    if (c == QStringLiteral("smartcardreader") || c == QStringLiteral("sdhost")
        || n.contains(QStringLiteral("card reader")) || n.contains(QStringLiteral("cardreader"))
        || n.contains(QStringLiteral("sd host"))) {
        return QStringLiteral("card_reader");
    }
    if ((c == QStringLiteral("system") || c == QStringLiteral("securitydevices"))
        && (n.contains(QStringLiteral("trusted platform")) || n.contains(QStringLiteral("tpm")))) {
        return QStringLiteral("tpm");
    }
    if (c == QStringLiteral("thermal") || n.contains(QStringLiteral("fan"))) {
        return QStringLiteral("cooling");
    }
    if (c == QStringLiteral("modem") || c == QStringLiteral("ports")
        || n.contains(QStringLiteral("thunderbolt")) || n.contains(QStringLiteral("docking"))) {
        return QStringLiteral("other");
    }
    return {};
}

void fillSetupApi(HardwareSnapshot &snapshot)
{
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE) {
        return;
    }
    SP_DEVINFO_DATA info;
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    for (DWORD index = 0; SetupDiEnumDeviceInfo(set, index, &info); ++index) {
        EnumeratedDevice device;
        const QString friendly = setupProperty(set, &info, SPDRP_FRIENDLYNAME);
        const QString description = setupProperty(set, &info, SPDRP_DEVICEDESC);
        device.name = friendly.isEmpty() ? description : friendly;
        device.description = description;
        device.manufacturer = setupProperty(set, &info, SPDRP_MFG);
        device.pnpClass = setupProperty(set, &info, SPDRP_CLASS);
        device.pnpId = instanceId(set, &info);
        device.source = QStringLiteral("SetupAPI PnP");
        if (device.name.isEmpty() || looksSoftwareNoise(device.name, device.pnpClass)) {
            continue;
        }
        device.kind = classify(device);
        if (device.kind == QStringLiteral("keyboard")) {
            addUnique(snapshot.keyboards, device);
        } else if (device.kind == QStringLiteral("touchpad")) {
            addUnique(snapshot.touchpads, device);
        } else if (device.kind == QStringLiteral("mouse")) {
            addUnique(snapshot.mice, device);
        } else if (device.kind == QStringLiteral("camera")) {
            addUnique(snapshot.cameras, device);
        } else if (device.kind == QStringLiteral("bluetooth")) {
            addUnique(snapshot.bluetoothAdapters, device);
        } else if (device.kind == QStringLiteral("usb_controller")) {
            addUnique(snapshot.usbControllers, device);
        } else if (device.kind == QStringLiteral("usb_device")) {
            addUnique(snapshot.usbDevices, device);
        } else if (device.kind == QStringLiteral("optical")) {
            addUnique(snapshot.opticalDrives, device);
        } else if (device.kind == QStringLiteral("fingerprint")) {
            addUnique(snapshot.fingerprintReaders, device);
        } else if (device.kind == QStringLiteral("card_reader")) {
            addUnique(snapshot.cardReaders, device);
        } else if (device.kind == QStringLiteral("cooling")) {
            addUnique(snapshot.coolingDevices, device);
        } else if (device.kind == QStringLiteral("tpm") && !snapshot.tpm.present) {
            snapshot.tpm.present = true;
            snapshot.tpm.manufacturer = device.manufacturer;
            snapshot.tpm.source = device.source;
        } else if (device.kind == QStringLiteral("other")) {
            addUnique(snapshot.otherDevices, device);
        } else if (device.kind == QStringLiteral("audio_controller")) {
            AudioDeviceSnapshot audio;
            audio.name = device.name;
            audio.pnpId = device.pnpId;
            bool exists = false;
            for (const AudioDeviceSnapshot &item : snapshot.audioDevices) {
                if (sameName(item.name, audio.name) || (!audio.pnpId.isEmpty() && item.pnpId == audio.pnpId)) {
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                snapshot.audioDevices.push_back(audio);
            }
        }
        ZeroMemory(&info, sizeof(info));
        info.cbSize = sizeof(info);
    }
    SetupDiDestroyDeviceInfoList(set);
}

void postProcessDevices(HardwareSnapshot &snapshot)
{
    auto listedElsewhere = [&](const EnumeratedDevice &device) {
        return alreadyHas(snapshot.keyboards, device) || alreadyHas(snapshot.touchpads, device)
            || alreadyHas(snapshot.mice, device) || alreadyHas(snapshot.cameras, device)
            || alreadyHas(snapshot.bluetoothAdapters, device)
            || alreadyHas(snapshot.opticalDrives, device)
            || alreadyHas(snapshot.fingerprintReaders, device)
            || alreadyHas(snapshot.cardReaders, device);
    };
    QVector<EnumeratedDevice> usb;
    for (const EnumeratedDevice &device : snapshot.usbDevices) {
        if (!listedElsewhere(device)) {
            usb.push_back(device);
        }
    }
    snapshot.usbDevices = usb;

    if (snapshot.touchpads.isEmpty() && snapshot.battery.present) {
        QVector<EnumeratedDevice> remainingMice;
        for (EnumeratedDevice mouse : snapshot.mice) {
            if (isGenericMouseName(mouse.name)) {
                mouse.kind = QStringLiteral("touchpad");
                if (mouse.description.isEmpty()) {
                    mouse.description = mouse.name;
                }
                mouse.name = I18n::t("Touchpad");
                addUnique(snapshot.touchpads, mouse);
            } else {
                remainingMice.push_back(mouse);
            }
        }
        snapshot.mice = remainingMice;
    } else if (!snapshot.touchpads.isEmpty()) {
        QVector<EnumeratedDevice> mice;
        for (const EnumeratedDevice &mouse : snapshot.mice) {
            if (isGenericMouseName(mouse.name)) {
                continue;
            }
            mice.push_back(mouse);
        }
        snapshot.mice = mice;
    }

    if (snapshot.keyboards.size() > 1) {
        int specific = 0;
        for (const EnumeratedDevice &device : snapshot.keyboards) {
            if (!isGenericKeyboardName(device.name)) {
                ++specific;
            }
        }
        if (specific == 0) {
            snapshot.keyboards = QVector<EnumeratedDevice>{snapshot.keyboards.first()};
        } else {
            QVector<EnumeratedDevice> kept;
            for (const EnumeratedDevice &device : snapshot.keyboards) {
                if (!isGenericKeyboardName(device.name)) {
                    kept.push_back(device);
                }
            }
            snapshot.keyboards = kept;
        }
    }
}

QString formFactorName(UINT factor)
{
    switch (factor) {
    case 1:
        return QStringLiteral("Speakers");
    case 3:
        return QStringLiteral("Headphones");
    case 4:
        return QStringLiteral("Headset");
    case 2:
        return QStringLiteral("Line");
    case 6:
        return QStringLiteral("SPDIF");
    case 8:
        return QStringLiteral("Microphone");
    default:
        return {};
    }
}

void fillAudioEndpoints(HardwareSnapshot &snapshot)
{
    IMMDeviceEnumerator *enumerator = nullptr;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator)))
        || enumerator == nullptr) {
        return;
    }
    auto collect = [&](EDataFlow flow) {
        IMMDeviceCollection *collection = nullptr;
        if (FAILED(enumerator->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &collection)) || collection == nullptr) {
            return;
        }
        UINT count = 0;
        collection->GetCount(&count);
        for (UINT i = 0; i < count; ++i) {
            IMMDevice *device = nullptr;
            if (FAILED(collection->Item(i, &device)) || device == nullptr) {
                continue;
            }
            IPropertyStore *store = nullptr;
            AudioEndpointSnapshot endpoint;
            endpoint.capture = flow == eCapture;
            endpoint.source = QStringLiteral("WASAPI MMDeviceEnumerator");
            if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &store)) && store != nullptr) {
                PROPVARIANT friendly;
                PropVariantInit(&friendly);
                if (SUCCEEDED(store->GetValue(PKEY_Device_FriendlyName, &friendly)) && friendly.vt == VT_LPWSTR) {
                    endpoint.name = QString::fromWCharArray(friendly.pwszVal).trimmed();
                }
                PropVariantClear(&friendly);
                PROPVARIANT form;
                PropVariantInit(&form);
                PROPERTYKEY formKey = PKEY_AudioEndpoint_FormFactor;
                if (SUCCEEDED(store->GetValue(formKey, &form)) && form.vt == VT_UI4) {
                    endpoint.formFactor = formFactorName(form.uintVal);
                }
                PropVariantClear(&form);
                store->Release();
            }
            device->Release();
            if (endpoint.name.isEmpty()
                || endpoint.name.contains(QStringLiteral("Microsoft GS Wavetable"), Qt::CaseInsensitive)) {
                continue;
            }
            bool exists = false;
            for (const AudioEndpointSnapshot &item : snapshot.audioEndpoints) {
                if (sameName(item.name, endpoint.name) && item.capture == endpoint.capture) {
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                snapshot.audioEndpoints.push_back(endpoint);
            }
        }
        collection->Release();
    };
    collect(eRender);
    collect(eCapture);
    enumerator->Release();
}
#endif

QString mapString(const QMap<QString, QVariant> &row, const QString &key)
{
    return row.value(key).toString().trimmed();
}

void fillWmiExtras(HardwareSnapshot &snapshot)
{
    WmiClient wmi;
    if (!wmi.isReady()) {
        return;
    }

    const auto keyboards = wmi.query(QStringLiteral(
        "SELECT Name, Description, PNPDeviceID, Manufacturer FROM Win32_Keyboard"));
    for (const auto &row : keyboards) {
        EnumeratedDevice device;
        device.name = mapString(row, QStringLiteral("Name"));
        device.description = mapString(row, QStringLiteral("Description"));
        device.manufacturer = mapString(row, QStringLiteral("Manufacturer"));
        device.pnpId = mapString(row, QStringLiteral("PNPDeviceID"));
        device.kind = QStringLiteral("keyboard");
        device.source = QStringLiteral("Win32_Keyboard");
        addUnique(snapshot.keyboards, device);
    }

    const auto pointing = wmi.query(QStringLiteral(
        "SELECT Name, Description, PNPDeviceID, Manufacturer, PointingType FROM Win32_PointingDevice"));
    for (const auto &row : pointing) {
        EnumeratedDevice device;
        device.name = mapString(row, QStringLiteral("Name"));
        device.description = mapString(row, QStringLiteral("Description"));
        device.manufacturer = mapString(row, QStringLiteral("Manufacturer"));
        device.pnpId = mapString(row, QStringLiteral("PNPDeviceID"));
        device.source = QStringLiteral("Win32_PointingDevice");
        const QString n = collapse(device.name + QLatin1Char(' ') + device.description);
        const int pointingType = row.value(QStringLiteral("PointingType")).toInt();
        if (pointingType == 7 || n.contains(QStringLiteral("touchpad")) || n.contains(QStringLiteral("synaptics"))
            || n.contains(QStringLiteral("elan")) || n.contains(QStringLiteral("clickpad"))
            || n.contains(I18n::t("Touchpad")) || n.contains(I18n::t("Touchpad"))) {
            device.kind = QStringLiteral("touchpad");
            addUnique(snapshot.touchpads, device);
        } else {
            device.kind = QStringLiteral("mouse");
            addUnique(snapshot.mice, device);
        }
    }

    const auto optical = wmi.query(QStringLiteral(
        "SELECT Name, Manufacturer, MediaType, Id FROM Win32_CDROMDrive"));
    for (const auto &row : optical) {
        EnumeratedDevice device;
        device.name = mapString(row, QStringLiteral("Name"));
        device.manufacturer = mapString(row, QStringLiteral("Manufacturer"));
        device.description = mapString(row, QStringLiteral("MediaType"));
        device.kind = QStringLiteral("optical");
        device.source = QStringLiteral("Win32_CDROMDrive");
        addUnique(snapshot.opticalDrives, device);
    }

    const auto fans = wmi.query(QStringLiteral("SELECT Name, Status, DesiredSpeed FROM Win32_Fan"));
    for (const auto &row : fans) {
        EnumeratedDevice device;
        device.name = mapString(row, QStringLiteral("Name"));
        device.description = mapString(row, QStringLiteral("Status"));
        device.kind = QStringLiteral("cooling");
        device.source = QStringLiteral("Win32_Fan");
        addUnique(snapshot.coolingDevices, device);
    }

    const auto tpmRows = wmi.query(QStringLiteral(
                                      "SELECT IsActivated_InitialValue, IsEnabled_InitialValue, SpecVersion, ManufacturerIdTxt "
                                      "FROM Win32_Tpm"),
                                  QStringLiteral("root\\cimv2\\Security\\MicrosoftTpm"));
    if (!tpmRows.isEmpty()) {
        const auto &row = tpmRows.first();
        snapshot.tpm.present = true;
        snapshot.tpm.enabled = row.value(QStringLiteral("IsEnabled_InitialValue")).toBool();
        snapshot.tpm.activated = row.value(QStringLiteral("IsActivated_InitialValue")).toBool();
        snapshot.tpm.specVersion = mapString(row, QStringLiteral("SpecVersion"));
        snapshot.tpm.manufacturer = mapString(row, QStringLiteral("ManufacturerIdTxt"));
        snapshot.tpm.source = QStringLiteral("Win32_Tpm");
    }
}

} // namespace

void PnpEnumerator::fill(HardwareSnapshot &snapshot)
{
#ifdef Q_OS_WIN
    fillSetupApi(snapshot);
    fillAudioEndpoints(snapshot);
#endif
    fillWmiExtras(snapshot);

    for (const QString &name : snapshot.imagingDevices) {
        EnumeratedDevice device;
        device.name = name;
        device.kind = QStringLiteral("camera");
        device.source = QStringLiteral("Win32_PnPEntity Camera/Image");
        addUnique(snapshot.cameras, device);
    }

    for (const ThermalZoneSnapshot &zone : snapshot.thermals) {
        if (!zone.temperatureC.has_value()) {
            continue;
        }
        EnumeratedDevice device;
        device.name = zone.name.isEmpty() ? QStringLiteral("ACPI thermal zone") : zone.name;
        device.description = QStringLiteral("%1 °C").arg(*zone.temperatureC, 0, 'f', 1);
        device.kind = QStringLiteral("cooling");
        device.source = QStringLiteral("MSAcpi_ThermalZoneTemperature");
        addUnique(snapshot.coolingDevices, device);
    }

#ifdef Q_OS_WIN
    postProcessDevices(snapshot);
#endif
}

} // namespace lc
