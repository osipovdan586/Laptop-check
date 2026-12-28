#include "DiagnosticEngine/DeviceProfile.h"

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

HardwareSnapshot collected()
{
    HardwareSnapshot hardware;
    hardware.collected = true;
    return hardware;
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    expect(DeviceProfile::includeAutomatic(DeviceType::Laptop, QStringLiteral("battery"), {}),
           "laptop_always_includes_battery");
    expect(DeviceProfile::includeAutomatic(DeviceType::Laptop, QStringLiteral("touchpad"), {}),
           "laptop_always_includes_touchpad");
    expect(DeviceProfile::includeAutomatic(DeviceType::Desktop, QStringLiteral("cpu"), {}),
           "desktop_includes_cpu");
    expect(DeviceProfile::includeAutomatic(DeviceType::Desktop, QStringLiteral("bios"), {}),
           "desktop_includes_motherboard_bios");
    expect(!DeviceProfile::includeAutomatic(DeviceType::Desktop, QStringLiteral("battery"), {}),
           "desktop_hides_battery_when_absent");
    expect(!DeviceProfile::includeAutomatic(DeviceType::Desktop, QStringLiteral("touchpad"), {}),
           "desktop_hides_touchpad_when_absent");
    expect(!DeviceProfile::includeManual(DeviceType::Desktop, QStringLiteral("touchpad"), {}),
           "desktop_hides_manual_touchpad_when_absent");

    HardwareSnapshot withBattery = collected();
    withBattery.battery.present = true;
    expect(DeviceProfile::includeAutomatic(DeviceType::Desktop, QStringLiteral("battery"), withBattery),
           "desktop_shows_battery_when_present");

    HardwareSnapshot withTouchpad = collected();
    EnumeratedDevice pad;
    pad.name = QStringLiteral("ELAN Touchpad");
    withTouchpad.touchpads << pad;
    expect(DeviceProfile::includeAutomatic(DeviceType::Desktop, QStringLiteral("touchpad"), withTouchpad),
           "desktop_shows_touchpad_when_present");
    expect(DeviceProfile::includeManual(DeviceType::Desktop, QStringLiteral("touchpad"), withTouchpad),
           "desktop_shows_manual_touchpad_when_present");

    HardwareSnapshot batteryOnly = collected();
    batteryOnly.battery.present = true;
    expect(DeviceProfile::inferredType(batteryOnly) == DeviceType::Unset,
           "battery_alone_does_not_infer_laptop");
    expect(DeviceProfile::mismatchWarning(DeviceType::Desktop, batteryOnly).isEmpty(),
           "battery_alone_does_not_warn_desktop");

    HardwareSnapshot desktopChassis = collected();
    desktopChassis.pcSystemType = 1;
    desktopChassis.chassisTypes << 3;
    expect(DeviceProfile::inferredType(desktopChassis) == DeviceType::Desktop,
           "desktop_chassis_inferred");
    expect(DeviceProfile::mismatchWarning(DeviceType::Desktop, desktopChassis).isEmpty(),
           "matching_desktop_no_warning");
    expect(!DeviceProfile::mismatchWarning(DeviceType::Laptop, desktopChassis).isEmpty(),
           "laptop_profile_on_desktop_warns");

    HardwareSnapshot laptopChassis = collected();
    laptopChassis.pcSystemType = 2;
    laptopChassis.chassisTypes << 10;
    expect(DeviceProfile::inferredType(laptopChassis) == DeviceType::Laptop,
           "laptop_chassis_inferred");
    expect(!DeviceProfile::mismatchWarning(DeviceType::Desktop, laptopChassis).isEmpty(),
           "desktop_profile_on_laptop_warns");
    expect(DeviceProfile::mismatchWarning(DeviceType::Laptop, laptopChassis).isEmpty(),
           "matching_laptop_no_warning");

    expect(deviceTypeFromCode(QStringLiteral("laptop")) == DeviceType::Laptop, "code_laptop");
    expect(deviceTypeFromCode(QStringLiteral("desktop")) == DeviceType::Desktop, "code_desktop");
    expect(deviceTypeFromCode(QString()) == DeviceType::Unset, "code_unset");
    expect(deviceTypeCode(DeviceType::Laptop) == QStringLiteral("laptop"), "code_out_laptop");

    std::cout << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
