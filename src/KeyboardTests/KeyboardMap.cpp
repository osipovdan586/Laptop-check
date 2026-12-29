#include "KeyboardTests/KeyboardMap.h"

#include <QHash>
#include <Qt>

namespace lc {
namespace {

constexpr int kRuIo = 0x0401;
constexpr int kRuA = 0x0410;
constexpr int kRuBe = 0x0411;
constexpr int kRuVe = 0x0412;
constexpr int kRuGhe = 0x0413;
constexpr int kRuDe = 0x0414;
constexpr int kRuIe = 0x0415;
constexpr int kRuZhe = 0x0416;
constexpr int kRuZe = 0x0417;
constexpr int kRuI = 0x0418;
constexpr int kRuShortI = 0x0419;
constexpr int kRuKa = 0x041A;
constexpr int kRuEl = 0x041B;
constexpr int kRuEm = 0x041C;
constexpr int kRuEn = 0x041D;
constexpr int kRuO = 0x041E;
constexpr int kRuPe = 0x041F;
constexpr int kRuEr = 0x0420;
constexpr int kRuEs = 0x0421;
constexpr int kRuTe = 0x0422;
constexpr int kRuU = 0x0423;
constexpr int kRuEf = 0x0424;
constexpr int kRuHa = 0x0425;
constexpr int kRuTse = 0x0426;
constexpr int kRuChe = 0x0427;
constexpr int kRuSha = 0x0428;
constexpr int kRuShcha = 0x0429;
constexpr int kRuHardsign = 0x042A;
constexpr int kRuYeru = 0x042B;
constexpr int kRuSoftsign = 0x042C;
constexpr int kRuE = 0x042D;
constexpr int kRuYu = 0x042E;
constexpr int kRuYa = 0x042F;

QVector<int> ru(int upper)
{
    return {upper, upper + 0x20};
}

quint32 packScan(quint32 scan, bool extended)
{
    return (scan & 0xFFu) | (extended ? 0x100u : 0u);
}

KeyboardPhysicalKey key(const char *id,
                        const QString &label,
                        quint8 scan,
                        bool extended,
                        quint32 vk,
                        int qtKey,
                        bool required = true,
                        QVector<int> alt = {})
{
    KeyboardPhysicalKey item;
    item.id = QString::fromLatin1(id);
    item.label = label;
    item.scanCode = scan;
    item.extended = extended;
    item.virtualKey = vk;
    item.qtKey = qtKey;
    item.altQtKeys = std::move(alt);
    item.required = required;
    return item;
}

const QVector<KeyboardPhysicalKey> &catalog()
{
    static const QVector<KeyboardPhysicalKey> keys = {
        key("Escape", QStringLiteral("Esc"), 0x01, false, 0x1B, Qt::Key_Escape),
        key("F1", QStringLiteral("F1"), 0x3B, false, 0x70, Qt::Key_F1),
        key("F2", QStringLiteral("F2"), 0x3C, false, 0x71, Qt::Key_F2),
        key("F3", QStringLiteral("F3"), 0x3D, false, 0x72, Qt::Key_F3),
        key("F4", QStringLiteral("F4"), 0x3E, false, 0x73, Qt::Key_F4),
        key("F5", QStringLiteral("F5"), 0x3F, false, 0x74, Qt::Key_F5),
        key("F6", QStringLiteral("F6"), 0x40, false, 0x75, Qt::Key_F6),
        key("F7", QStringLiteral("F7"), 0x41, false, 0x76, Qt::Key_F7),
        key("F8", QStringLiteral("F8"), 0x42, false, 0x77, Qt::Key_F8),
        key("F9", QStringLiteral("F9"), 0x43, false, 0x78, Qt::Key_F9),
        key("F10", QStringLiteral("F10"), 0x44, false, 0x79, Qt::Key_F10),
        key("F11", QStringLiteral("F11"), 0x57, false, 0x7A, Qt::Key_F11),
        key("F12", QStringLiteral("F12"), 0x58, false, 0x7B, Qt::Key_F12),

        key("Grave", QStringLiteral("`"), 0x29, false, 0xC0, Qt::Key_QuoteLeft, true,
            QVector<int>{kRuIo, kRuIo + 0x50, Qt::Key_AsciiTilde}),
        key("Digit1", QStringLiteral("1"), 0x02, false, 0x31, Qt::Key_1),
        key("Digit2", QStringLiteral("2"), 0x03, false, 0x32, Qt::Key_2),
        key("Digit3", QStringLiteral("3"), 0x04, false, 0x33, Qt::Key_3),
        key("Digit4", QStringLiteral("4"), 0x05, false, 0x34, Qt::Key_4),
        key("Digit5", QStringLiteral("5"), 0x06, false, 0x35, Qt::Key_5),
        key("Digit6", QStringLiteral("6"), 0x07, false, 0x36, Qt::Key_6),
        key("Digit7", QStringLiteral("7"), 0x08, false, 0x37, Qt::Key_7),
        key("Digit8", QStringLiteral("8"), 0x09, false, 0x38, Qt::Key_8),
        key("Digit9", QStringLiteral("9"), 0x0A, false, 0x39, Qt::Key_9),
        key("Digit0", QStringLiteral("0"), 0x0B, false, 0x30, Qt::Key_0),
        key("Minus", QStringLiteral("-"), 0x0C, false, 0xBD, Qt::Key_Minus),
        key("Equal", QStringLiteral("="), 0x0D, false, 0xBB, Qt::Key_Equal),
        key("Backspace", QStringLiteral("Backspace"), 0x0E, false, 0x08, Qt::Key_Backspace),

        key("Tab", QStringLiteral("Tab"), 0x0F, false, 0x09, Qt::Key_Tab),
        key("KeyQ", QStringLiteral("Q"), 0x10, false, 0x51, Qt::Key_Q, true, ru(kRuShortI)),
        key("KeyW", QStringLiteral("W"), 0x11, false, 0x57, Qt::Key_W, true, ru(kRuTse)),
        key("KeyE", QStringLiteral("E"), 0x12, false, 0x45, Qt::Key_E, true, ru(kRuU)),
        key("KeyR", QStringLiteral("R"), 0x13, false, 0x52, Qt::Key_R, true, ru(kRuKa)),
        key("KeyT", QStringLiteral("T"), 0x14, false, 0x54, Qt::Key_T, true, ru(kRuIe)),
        key("KeyY", QStringLiteral("Y"), 0x15, false, 0x59, Qt::Key_Y, true, ru(kRuEn)),
        key("KeyU", QStringLiteral("U"), 0x16, false, 0x55, Qt::Key_U, true, ru(kRuGhe)),
        key("KeyI", QStringLiteral("I"), 0x17, false, 0x49, Qt::Key_I, true, ru(kRuSha)),
        key("KeyO", QStringLiteral("O"), 0x18, false, 0x4F, Qt::Key_O, true, ru(kRuShcha)),
        key("KeyP", QStringLiteral("P"), 0x19, false, 0x50, Qt::Key_P, true, ru(kRuZe)),
        key("BracketLeft", QStringLiteral("["), 0x1A, false, 0xDB, Qt::Key_BracketLeft, true, ru(kRuHa)),
        key("BracketRight", QStringLiteral("]"), 0x1B, false, 0xDD, Qt::Key_BracketRight, true, ru(kRuHardsign)),
        key("Backslash", QStringLiteral("\\"), 0x2B, false, 0xDC, Qt::Key_Backslash),

        key("CapsLock", QStringLiteral("Caps"), 0x3A, false, 0x14, Qt::Key_CapsLock),
        key("KeyA", QStringLiteral("A"), 0x1E, false, 0x41, Qt::Key_A, true, ru(kRuEf)),
        key("KeyS", QStringLiteral("S"), 0x1F, false, 0x53, Qt::Key_S, true, ru(kRuYeru)),
        key("KeyD", QStringLiteral("D"), 0x20, false, 0x44, Qt::Key_D, true, ru(kRuVe)),
        key("KeyF", QStringLiteral("F"), 0x21, false, 0x46, Qt::Key_F, true, ru(kRuA)),
        key("KeyG", QStringLiteral("G"), 0x22, false, 0x47, Qt::Key_G, true, ru(kRuPe)),
        key("KeyH", QStringLiteral("H"), 0x23, false, 0x48, Qt::Key_H, true, ru(kRuEr)),
        key("KeyJ", QStringLiteral("J"), 0x24, false, 0x4A, Qt::Key_J, true, ru(kRuO)),
        key("KeyK", QStringLiteral("K"), 0x25, false, 0x4B, Qt::Key_K, true, ru(kRuEl)),
        key("KeyL", QStringLiteral("L"), 0x26, false, 0x4C, Qt::Key_L, true, ru(kRuDe)),
        key("Semicolon", QStringLiteral(";"), 0x27, false, 0xBA, Qt::Key_Semicolon, true, ru(kRuZhe)),
        key("Apostrophe", QStringLiteral("'"), 0x28, false, 0xDE, Qt::Key_Apostrophe, true, ru(kRuE)),
        key("Enter", QStringLiteral("Enter"), 0x1C, false, 0x0D, Qt::Key_Return, true, {Qt::Key_Enter}),

        key("IntlBackslash", QStringLiteral("<>"), 0x56, false, 0xE2, Qt::Key_Bar, false),

        key("ShiftLeft", QStringLiteral("Shift"), 0x2A, false, 0xA0, Qt::Key_Shift),
        key("KeyZ", QStringLiteral("Z"), 0x2C, false, 0x5A, Qt::Key_Z, true, ru(kRuYa)),
        key("KeyX", QStringLiteral("X"), 0x2D, false, 0x58, Qt::Key_X, true, ru(kRuChe)),
        key("KeyC", QStringLiteral("C"), 0x2E, false, 0x43, Qt::Key_C, true, ru(kRuEs)),
        key("KeyV", QStringLiteral("V"), 0x2F, false, 0x56, Qt::Key_V, true, ru(kRuEm)),
        key("KeyB", QStringLiteral("B"), 0x30, false, 0x42, Qt::Key_B, true, ru(kRuI)),
        key("KeyN", QStringLiteral("N"), 0x31, false, 0x4E, Qt::Key_N, true, ru(kRuTe)),
        key("KeyM", QStringLiteral("M"), 0x32, false, 0x4D, Qt::Key_M, true, ru(kRuSoftsign)),
        key("Comma", QStringLiteral(","), 0x33, false, 0xBC, Qt::Key_Comma, true, ru(kRuBe)),
        key("Period", QStringLiteral("."), 0x34, false, 0xBE, Qt::Key_Period, true, ru(kRuYu)),
        key("Slash", QStringLiteral("/"), 0x35, false, 0xBF, Qt::Key_Slash),
        key("ShiftRight", QStringLiteral("Shift"), 0x36, false, 0xA1, Qt::Key_Shift),

        key("CtrlLeft", QStringLiteral("Ctrl"), 0x1D, false, 0xA2, Qt::Key_Control),
        key("WinLeft", QStringLiteral("Win"), 0x5B, true, 0x5B, Qt::Key_Meta, false),
        key("AltLeft", QStringLiteral("Alt"), 0x38, false, 0xA4, Qt::Key_Alt),
        key("Space", QStringLiteral("Space"), 0x39, false, 0x20, Qt::Key_Space),
        key("AltRight", QStringLiteral("Alt"), 0x38, true, 0xA5, Qt::Key_Alt, true, {Qt::Key_AltGr}),
        key("WinRight", QStringLiteral("Win"), 0x5C, true, 0x5C, Qt::Key_Meta, false),
        key("Menu", QStringLiteral("Menu"), 0x5D, true, 0x5D, Qt::Key_Menu, false),
        key("CtrlRight", QStringLiteral("Ctrl"), 0x1D, true, 0xA3, Qt::Key_Control),

        key("Left", QStringLiteral("←"), 0x4B, true, 0x25, Qt::Key_Left),
        key("Up", QStringLiteral("↑"), 0x48, true, 0x26, Qt::Key_Up),
        key("Down", QStringLiteral("↓"), 0x50, true, 0x28, Qt::Key_Down),
        key("Right", QStringLiteral("→"), 0x4D, true, 0x27, Qt::Key_Right),

        key("Insert", QStringLiteral("Ins"), 0x52, true, 0x2D, Qt::Key_Insert, false),
        key("Delete", QStringLiteral("Del"), 0x53, true, 0x2E, Qt::Key_Delete, false),
        key("Home", QStringLiteral("Home"), 0x47, true, 0x24, Qt::Key_Home, false),
        key("End", QStringLiteral("End"), 0x4F, true, 0x23, Qt::Key_End, false),
        key("PageUp", QStringLiteral("PgUp"), 0x49, true, 0x21, Qt::Key_PageUp, false),
        key("PageDown", QStringLiteral("PgDn"), 0x51, true, 0x22, Qt::Key_PageDown, false),
        key("PrintScreen", QStringLiteral("PrtSc"), 0x37, true, 0x2C, Qt::Key_Print, false),
        key("ScrollLock", QStringLiteral("ScrLk"), 0x46, false, 0x91, Qt::Key_ScrollLock, false),
        key("Pause", QStringLiteral("Pause"), 0x45, false, 0x13, Qt::Key_Pause, false),

        key("NumLock", QStringLiteral("Num"), 0x45, true, 0x90, Qt::Key_NumLock, false),
        key("NumDiv", QStringLiteral("/"), 0x35, true, 0x6F, Qt::Key_Slash, false),
        key("NumMul", QStringLiteral("*"), 0x37, false, 0x6A, Qt::Key_Asterisk, false),
        key("NumSub", QStringLiteral("-"), 0x4A, false, 0x6D, Qt::Key_Minus, false),
        key("NumAdd", QStringLiteral("+"), 0x4E, false, 0x6B, Qt::Key_Plus, false),
        key("NumEnter", QStringLiteral("Enter"), 0x1C, true, 0x0D, Qt::Key_Enter, false),
        key("Num7", QStringLiteral("7"), 0x47, false, 0x67, Qt::Key_7, false),
        key("Num8", QStringLiteral("8"), 0x48, false, 0x68, Qt::Key_8, false),
        key("Num9", QStringLiteral("9"), 0x49, false, 0x69, Qt::Key_9, false),
        key("Num4", QStringLiteral("4"), 0x4B, false, 0x64, Qt::Key_4, false),
        key("Num5", QStringLiteral("5"), 0x4C, false, 0x65, Qt::Key_5, false),
        key("Num6", QStringLiteral("6"), 0x4D, false, 0x66, Qt::Key_6, false),
        key("Num1", QStringLiteral("1"), 0x4F, false, 0x61, Qt::Key_1, false),
        key("Num2", QStringLiteral("2"), 0x50, false, 0x62, Qt::Key_2, false),
        key("Num3", QStringLiteral("3"), 0x51, false, 0x63, Qt::Key_3, false),
        key("Num0", QStringLiteral("0"), 0x52, false, 0x60, Qt::Key_0, false),
        key("NumDecimal", QStringLiteral("."), 0x53, false, 0x6E, Qt::Key_Period, false),
    };
    return keys;
}

const QHash<quint32, int> &scanIndex()
{
    static const QHash<quint32, int> index = [] {
        QHash<quint32, int> map;
        const auto &keys = catalog();
        for (int i = 0; i < keys.size(); ++i) {
            map.insert(packScan(keys[i].scanCode, keys[i].extended), i);
        }
        return map;
    }();
    return index;
}

} // namespace

QVector<KeyboardPhysicalKey> KeyboardMap::allKeys()
{
    return catalog();
}

void KeyboardMap::decodeScanCode(quint32 nativeScanCode, quint8 &scan, bool &extended)
{
    extended = (nativeScanCode & 0x100u) != 0 || (nativeScanCode & 0xE000u) != 0;
    scan = static_cast<quint8>(nativeScanCode & 0xFFu);
    if (extended && (nativeScanCode & 0xFFu) == 0u && nativeScanCode > 0x100u) {
        scan = static_cast<quint8>((nativeScanCode >> 8) & 0xFFu);
    }
}

quint32 KeyboardMap::physicalKeyToken(quint8 scan, bool extended)
{
    return packScan(scan, extended);
}

std::optional<KeyboardPhysicalKey> KeyboardMap::resolve(quint32 scanCode,
                                                        bool extended,
                                                        quint32 virtualKey,
                                                        int qtKey)
{
    const auto &keys = catalog();
    quint8 scan = 0;
    bool useExtended = extended;
    if (scanCode <= 0xFFu) {
        scan = static_cast<quint8>(scanCode);
    } else {
        decodeScanCode(scanCode, scan, useExtended);
    }
    if (extended) {
        useExtended = true;
    }

    auto byScan = [&](quint8 code, bool ext) -> std::optional<KeyboardPhysicalKey> {
        const auto it = scanIndex().constFind(packScan(code, ext));
        if (it == scanIndex().cend()) {
            return std::nullopt;
        }
        return keys[*it];
    };

    if (virtualKey == 0x90) {
        return byScan(0x45, true);
    }
    if (virtualKey == 0x13) {
        return byScan(0x45, false);
    }
    if (virtualKey == 0x2C && scan == 0) {
        return byScan(0x37, true);
    }

    if (scan != 0) {
        if (std::optional<KeyboardPhysicalKey> hit = byScan(scan, useExtended)) {
            return hit;
        }
    }

    if (virtualKey == 0xA0 || virtualKey == 0x10) {
        return byScan(0x2A, false);
    }
    if (virtualKey == 0xA1) {
        return byScan(0x36, false);
    }
    if (virtualKey == 0xA2 || (virtualKey == 0x11 && !useExtended)) {
        return byScan(0x1D, false);
    }
    if (virtualKey == 0xA3) {
        return byScan(0x1D, true);
    }
    if (virtualKey == 0xA4 || virtualKey == 0x12) {
        return byScan(0x38, false);
    }
    if (virtualKey == 0xA5) {
        return byScan(0x38, true);
    }

    if (scan == 0 && virtualKey == 0 && qtKey != 0) {
        for (const KeyboardPhysicalKey &item : keys) {
            if (item.qtKey == qtKey || item.altQtKeys.contains(qtKey)) {
                return item;
            }
        }
    }
    return std::nullopt;
}

} // namespace lc
