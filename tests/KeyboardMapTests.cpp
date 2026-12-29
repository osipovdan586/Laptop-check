#include "KeyboardTests/KeyboardLayout.h"
#include "KeyboardTests/KeyboardMap.h"

#include <QCoreApplication>
#include <QStringList>
#include <Qt>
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

QString resolveId(quint32 scan, bool extended, quint32 vk, int qtKey)
{
    const auto key = KeyboardMap::resolve(scan, extended, vk, qtKey);
    return key ? key->id : QString();
}

void testLettersByScanIndependentOfLayout()
{
    expect(resolveId(0x10, false, 0x51, Qt::Key_Q) == QStringLiteral("KeyQ"), "scan_q_en");
    expect(resolveId(0x10, false, 0x51, 0x0419) == QStringLiteral("KeyQ"),
           "scan_q_ru_still_q");
    expect(resolveId(0x11, false, 0x57, 0x0426) == QStringLiteral("KeyW"), "scan_w_ru");
    expect(resolveId(0x1E, false, 0x41, 0x0424) == QStringLiteral("KeyA"), "scan_a_ru");
    expect(resolveId(0, false, 0, 0x042F) == QStringLiteral("KeyZ"), "qt_cyrillic_ya_is_z");
}

void testDigitsAndFunctionKeys()
{
    expect(resolveId(0x02, false, 0x31, Qt::Key_1) == QStringLiteral("Digit1"), "digit_1");
    expect(resolveId(0x0B, false, 0x30, Qt::Key_0) == QStringLiteral("Digit0"), "digit_0");
    expect(resolveId(0x3B, false, 0x70, Qt::Key_F1) == QStringLiteral("F1"), "f1");
    expect(resolveId(0x58, false, 0x7B, Qt::Key_F12) == QStringLiteral("F12"), "f12");
    expect(resolveId(0x01, false, 0x1B, Qt::Key_Escape) == QStringLiteral("Escape"), "escape");
}

void testModifiersLeftRight()
{
    expect(resolveId(0x2A, false, 0xA0, Qt::Key_Shift) == QStringLiteral("ShiftLeft"), "shift_left_scan");
    expect(resolveId(0x36, false, 0xA1, Qt::Key_Shift) == QStringLiteral("ShiftRight"), "shift_right_scan");
    expect(resolveId(0x1D, false, 0xA2, Qt::Key_Control) == QStringLiteral("CtrlLeft"), "ctrl_left");
    expect(resolveId(0x1D, true, 0xA3, Qt::Key_Control) == QStringLiteral("CtrlRight"), "ctrl_right");
    expect(resolveId(0x38, false, 0xA4, Qt::Key_Alt) == QStringLiteral("AltLeft"), "alt_left");
    expect(resolveId(0x38, true, 0xA5, Qt::Key_Alt) == QStringLiteral("AltRight"), "alt_right");
    const QString left = resolveId(0x2A, false, 0x10, Qt::Key_Shift);
    const QString right = resolveId(0x36, false, 0x10, Qt::Key_Shift);
    expect(left != right, "left_and_right_shift_differ", left + QStringLiteral("/") + right);
}

void testNavigationAndNumpad()
{
    expect(resolveId(0x4B, true, 0x25, Qt::Key_Left) == QStringLiteral("Left"), "arrow_left");
    expect(resolveId(0x4B, false, 0x64, Qt::Key_4) == QStringLiteral("Num4"), "num4_not_arrow");
    expect(resolveId(0x48, true, 0x26, Qt::Key_Up) == QStringLiteral("Up"), "arrow_up");
    expect(resolveId(0x48, false, 0x68, Qt::Key_8) == QStringLiteral("Num8"), "num8_not_up");
    expect(resolveId(0x47, true, 0x24, Qt::Key_Home) == QStringLiteral("Home"), "home");
    expect(resolveId(0x47, false, 0x67, Qt::Key_7) == QStringLiteral("Num7"), "num7_not_home");
    expect(resolveId(0x53, true, 0x2E, Qt::Key_Delete) == QStringLiteral("Delete"), "delete_not_num");
    expect(resolveId(0x53, false, 0x6E, Qt::Key_Period) == QStringLiteral("NumDecimal"), "num_decimal");
    expect(resolveId(0x1C, false, 0x0D, Qt::Key_Return) == QStringLiteral("Enter"), "main_enter");
    expect(resolveId(0x1C, true, 0x0D, Qt::Key_Enter) == QStringLiteral("NumEnter"), "num_enter");
    expect(resolveId(0x52, true, 0x2D, Qt::Key_Insert) == QStringLiteral("Insert"), "insert");
    expect(resolveId(0x53, true, 0x2E, Qt::Key_Delete) == QStringLiteral("Delete"), "delete");
}

void testCatalogCompleteness()
{
    const auto keys = KeyboardMap::allKeys();
    QStringList ids;
    for (const auto &key : keys) {
        ids << key.id;
    }
    const QStringList required = {
        QStringLiteral("KeyA"), QStringLiteral("KeyZ"), QStringLiteral("Digit5"),
        QStringLiteral("F5"), QStringLiteral("Space"), QStringLiteral("Tab"),
        QStringLiteral("CapsLock"), QStringLiteral("Backspace"), QStringLiteral("Enter"),
        QStringLiteral("ShiftLeft"), QStringLiteral("ShiftRight"),
        QStringLiteral("CtrlLeft"), QStringLiteral("CtrlRight"),
        QStringLiteral("AltLeft"), QStringLiteral("AltRight"),
        QStringLiteral("Left"), QStringLiteral("Up"), QStringLiteral("Down"), QStringLiteral("Right"),
        QStringLiteral("PrintScreen"), QStringLiteral("ScrollLock"), QStringLiteral("Pause"),
        QStringLiteral("NumLock"), QStringLiteral("Num0"), QStringLiteral("NumEnter")
    };
    for (const QString &id : required) {
        expect(ids.contains(id), qPrintable(QStringLiteral("catalog_%1").arg(id)), id);
    }
}

void testDuplicateResolveStable()
{
    const QString first = resolveId(0x10, false, 0x51, Qt::Key_Q);
    const QString second = resolveId(0x10, false, 0x51, 0x0419);
    expect(first == second && first == QStringLiteral("KeyQ"), "repeat_same_physical_key");
}

void testLayoutPresets()
{
    auto opts = KeyboardLayout::optionsForFormat(KeyboardFormat::Laptop);
    const auto visible = KeyboardLayout::visibleKeyIds(opts);
    expect(!visible.contains(QStringLiteral("Num0")), "laptop_no_numpad");
    expect(visible.contains(QStringLiteral("KeyQ")), "laptop_has_letters");

    opts = KeyboardLayout::optionsForFormat(KeyboardFormat::FullSize100);
    expect(KeyboardLayout::visibleKeyIds(opts).contains(QStringLiteral("Num0")), "full_has_numpad");
}

void testUserReportedLabel()
{
    expect(keyTestSourceLabel(KeyTestSource::UserReported) == QStringLiteral("USER_REPORTED"),
           "user_reported_label");
    expect(keyTestSourceLabel(KeyTestSource::AutomaticallyDetected)
               == QStringLiteral("AUTOMATICALLY_DETECTED"),
           "automatic_label");
    expect(keyTestSourceLabel(KeyTestSource::UserReported) != QStringLiteral("AUTOMATICALLY_DETECTED"),
           "manual_not_automatic");
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    testLettersByScanIndependentOfLayout();
    testDigitsAndFunctionKeys();
    testModifiersLeftRight();
    testNavigationAndNumpad();
    testLayoutPresets();
    testCatalogCompleteness();
    testDuplicateResolveStable();
    testUserReportedLabel();
    std::cout << "\n" << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
