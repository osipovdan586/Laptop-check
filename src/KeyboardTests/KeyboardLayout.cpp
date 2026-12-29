#include "KeyboardTests/KeyboardLayout.h"

#include "KeyboardTests/KeyboardMap.h"
#include "i18n/I18n.h"

namespace lc {
namespace {

bool regionEnabled(const KeyboardLayoutOptions &options, KeyboardRegion region)
{
    switch (region) {
    case KeyboardRegion::FunctionRow:
        return options.functionRow;
    case KeyboardRegion::MainBlock:
        return options.mainBlock;
    case KeyboardRegion::Navigation:
        return options.navigation;
    case KeyboardRegion::Arrows:
        return options.arrows;
    case KeyboardRegion::NumPad:
        return options.numPad;
    case KeyboardRegion::Additional:
        return options.additional;
    }
    return true;
}

bool isIsoOnlyKey(const QString &id)
{
    return id == QStringLiteral("IntlBackslash");
}

} // namespace

QString KeyboardLayout::formatLabel(KeyboardFormat format)
{
    switch (format) {
    case KeyboardFormat::FullSize100:
        return I18n::t("100% Full Size");
    case KeyboardFormat::Size96:
        return I18n::t("96%");
    case KeyboardFormat::TKL80:
        return I18n::t("80% TKL");
    case KeyboardFormat::Size75:
        return I18n::t("75%");
    case KeyboardFormat::Size65:
        return I18n::t("65%");
    case KeyboardFormat::Size60:
        return I18n::t("60%");
    case KeyboardFormat::Size40:
        return I18n::t("40%");
    case KeyboardFormat::Laptop:
        return I18n::t("Laptop Keyboard");
    case KeyboardFormat::Custom:
        return I18n::t("Custom Layout");
    }
    return I18n::t("Laptop Keyboard");
}

QVector<KeyboardFormat> KeyboardLayout::selectableFormats()
{
    return {KeyboardFormat::FullSize100, KeyboardFormat::Size96,   KeyboardFormat::TKL80,
            KeyboardFormat::Size75,      KeyboardFormat::Size65,   KeyboardFormat::Size60,
            KeyboardFormat::Size40,      KeyboardFormat::Laptop,   KeyboardFormat::Custom};
}

KeyboardRegion KeyboardLayout::regionForKey(const QString &keyId)
{
    static const QStringList function = {
        QStringLiteral("Escape"), QStringLiteral("F1"),  QStringLiteral("F2"),  QStringLiteral("F3"),
        QStringLiteral("F4"),     QStringLiteral("F5"),  QStringLiteral("F6"),  QStringLiteral("F7"),
        QStringLiteral("F8"),     QStringLiteral("F9"),  QStringLiteral("F10"), QStringLiteral("F11"),
        QStringLiteral("F12"),    QStringLiteral("PrintScreen"), QStringLiteral("ScrollLock"),
        QStringLiteral("Pause")};
    static const QStringList navigation = {QStringLiteral("Insert"), QStringLiteral("Delete"),
                                           QStringLiteral("Home"),   QStringLiteral("End"),
                                           QStringLiteral("PageUp"), QStringLiteral("PageDown")};
    static const QStringList arrows = {QStringLiteral("Left"), QStringLiteral("Up"),
                                       QStringLiteral("Down"), QStringLiteral("Right")};
    static const QStringList numPad = {
        QStringLiteral("NumLock"),   QStringLiteral("NumDiv"),    QStringLiteral("NumMul"),
        QStringLiteral("NumSub"),    QStringLiteral("NumAdd"),    QStringLiteral("NumEnter"),
        QStringLiteral("Num7"),      QStringLiteral("Num8"),      QStringLiteral("Num9"),
        QStringLiteral("Num4"),      QStringLiteral("Num5"),      QStringLiteral("Num6"),
        QStringLiteral("Num1"),      QStringLiteral("Num2"),      QStringLiteral("Num3"),
        QStringLiteral("Num0"),      QStringLiteral("NumDecimal")};
    static const QStringList additional = {QStringLiteral("WinLeft"),  QStringLiteral("WinRight"),
                                           QStringLiteral("Menu"),     QStringLiteral("PrintScreen"),
                                           QStringLiteral("ScrollLock"), QStringLiteral("Pause")};

    if (function.contains(keyId)) {
        return KeyboardRegion::FunctionRow;
    }
    if (navigation.contains(keyId)) {
        return KeyboardRegion::Navigation;
    }
    if (arrows.contains(keyId)) {
        return KeyboardRegion::Arrows;
    }
    if (numPad.contains(keyId)) {
        return KeyboardRegion::NumPad;
    }
    if (additional.contains(keyId)) {
        return KeyboardRegion::Additional;
    }
    return KeyboardRegion::MainBlock;
}

KeyboardLayoutOptions KeyboardLayout::optionsForFormat(KeyboardFormat format)
{
    KeyboardLayoutOptions options;
    options.format = format;
    switch (format) {
    case KeyboardFormat::FullSize100:
    case KeyboardFormat::Size96:
        options.functionRow = true;
        options.mainBlock = true;
        options.navigation = true;
        options.arrows = true;
        options.numPad = true;
        options.additional = true;
        break;
    case KeyboardFormat::TKL80:
        options.numPad = false;
        break;
    case KeyboardFormat::Size75:
        options.numPad = false;
        options.navigation = true;
        options.arrows = true;
        break;
    case KeyboardFormat::Size65:
        options.numPad = false;
        options.navigation = false;
        options.arrows = true;
        options.functionRow = true;
        break;
    case KeyboardFormat::Size60:
        options.numPad = false;
        options.navigation = false;
        options.functionRow = false;
        options.arrows = true;
        break;
    case KeyboardFormat::Size40:
        options.numPad = false;
        options.navigation = false;
        options.functionRow = false;
        options.arrows = false;
        options.additional = false;
        break;
    case KeyboardFormat::Laptop:
        options.numPad = false;
        options.functionRow = true;
        options.navigation = true;
        options.arrows = true;
        options.additional = true;
        break;
    case KeyboardFormat::Custom:
        options.numPad = false;
        break;
    }
    return options;
}

QStringList KeyboardLayout::visibleKeyIds(const KeyboardLayoutOptions &options)
{
    QStringList ids;
    const auto all = KeyboardMap::allKeys();
    for (const KeyboardPhysicalKey &key : all) {
        if (isIsoOnlyKey(key.id) && options.standard != KeyboardStd::ISO) {
            continue;
        }
        if (!regionEnabled(options, regionForKey(key.id))) {
            continue;
        }
        ids << key.id;
    }
    return ids;
}

QStringList KeyboardLayout::requiredKeyIds(const KeyboardLayoutOptions &options)
{
    QStringList ids;
    const auto all = KeyboardMap::allKeys();
    for (const KeyboardPhysicalKey &key : all) {
        if (isIsoOnlyKey(key.id) && options.standard != KeyboardStd::ISO) {
            continue;
        }
        const KeyboardRegion region = regionForKey(key.id);
        if (!regionEnabled(options, region)) {
            continue;
        }
        if (region == KeyboardRegion::NumPad || region == KeyboardRegion::Additional) {
            continue;
        }
        if (region == KeyboardRegion::FunctionRow && key.id != QStringLiteral("Escape")
            && !key.id.startsWith(QLatin1String("F"))) {
            continue;
        }
        ids << key.id;
    }
    return ids;
}

} // namespace lc