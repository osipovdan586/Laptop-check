#include "DiagnosticEngine/DeviceProfile.h"

#include "i18n/I18n.h"

namespace lc {
namespace {

bool isLaptopChassis(int type)
{
    switch (type) {
    case 8:  // Portable
    case 9:  // Laptop
    case 10: // Notebook
    case 11: // Hand Held
    case 12: // Docking Station
    case 14: // Sub Notebook
    case 30: // Tablet
    case 31: // Convertible
    case 32: // Detachable
        return true;
    default:
        return false;
    }
}

bool isDesktopChassis(int type)
{
    switch (type) {
    case 3:  // Desktop
    case 4:  // Low Profile Desktop
    case 5:  // Pizza Box
    case 6:  // Mini Tower
    case 7:  // Tower
    case 13: // All in One
    case 15: // Space-saving
    case 16: // Lunch Box
    case 17: // Main Server Chassis
    case 24: // Sealed-case PC
    case 35: // Mini PC
    case 36: // Stick PC
        return true;
    default:
        return false;
    }
}

} // namespace

bool DeviceProfile::includeAutomatic(DeviceType type, const QString &moduleId, const HardwareSnapshot &hardware)
{
    if (type != DeviceType::Desktop) {
        return true;
    }
    if (moduleId == QStringLiteral("battery")) {
        return hardware.battery.present;
    }
    if (moduleId == QStringLiteral("touchpad")) {
        return !hardware.touchpads.isEmpty();
    }
    return true;
}

bool DeviceProfile::includeManual(DeviceType type, const QString &testId, const HardwareSnapshot &hardware)
{
    if (type != DeviceType::Desktop) {
        return true;
    }
    if (testId == QStringLiteral("touchpad")) {
        return !hardware.touchpads.isEmpty();
    }
    return true;
}

DeviceType DeviceProfile::inferredType(const HardwareSnapshot &hardware)
{
    int laptopScore = 0;
    int desktopScore = 0;

    if (hardware.pcSystemType == 2 || hardware.pcSystemType == 8) {
        laptopScore += 3;
    } else if (hardware.pcSystemType == 1 || hardware.pcSystemType == 3) {
        desktopScore += 3;
    }

    for (int chassis : hardware.chassisTypes) {
        if (isLaptopChassis(chassis)) {
            laptopScore += 3;
        }
        if (isDesktopChassis(chassis)) {
            desktopScore += 3;
        }
    }

    // Supporting clues only — never enough on their own.
    if (hardware.battery.present) {
        laptopScore += 1;
    }
    if (!hardware.touchpads.isEmpty()) {
        laptopScore += 1;
    }

    if (laptopScore >= desktopScore + 3) {
        return DeviceType::Laptop;
    }
    if (desktopScore >= laptopScore + 3) {
        return DeviceType::Desktop;
    }
    return DeviceType::Unset;
}

QString DeviceProfile::mismatchWarning(DeviceType selected, const HardwareSnapshot &hardware)
{
    if (selected == DeviceType::Unset || !hardware.collected) {
        return {};
    }
    const DeviceType inferred = inferredType(hardware);
    if (inferred == DeviceType::Unset || inferred == selected) {
        return {};
    }
    if (selected == DeviceType::Laptop) {
        return I18n::t(
            "The selected profile does not match this machine. Windows chassis data looks like a desktop, "
            "but Laptop is selected. Detected hardware is still listed; only the check list follows the chosen profile.");
    }
    return I18n::t(
        "The selected profile does not match this machine. Windows chassis data looks like a laptop, "
        "but Desktop PC is selected. Detected hardware is still listed; only the check list follows the chosen profile.");
}

} // namespace lc
