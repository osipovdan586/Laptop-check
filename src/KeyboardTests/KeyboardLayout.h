#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

namespace lc {

enum class KeyboardFormat {
    FullSize100,
    Size96,
    TKL80,
    Size75,
    Size65,
    Size60,
    Size40,
    Laptop,
    Custom
};

enum class KeyboardRegion {
    FunctionRow,
    MainBlock,
    Navigation,
    Arrows,
    NumPad,
    Additional
};

enum class KeyboardStd {
    ANSI,
    ISO
};

struct KeyboardLayoutOptions {
    KeyboardFormat format = KeyboardFormat::Laptop;
    KeyboardStd standard = KeyboardStd::ANSI;
    bool functionRow = true;
    bool mainBlock = true;
    bool navigation = true;
    bool arrows = true;
    bool numPad = false;
    bool additional = true;
};

class KeyboardLayout {
public:
    static QString formatLabel(KeyboardFormat format);
    static QVector<KeyboardFormat> selectableFormats();

    static KeyboardRegion regionForKey(const QString &keyId);
    static KeyboardLayoutOptions optionsForFormat(KeyboardFormat format);

    /** Key ids that appear on the virtual keyboard for the chosen layout. */
    static QStringList visibleKeyIds(const KeyboardLayoutOptions &options);

    /** Keys that must be exercised for a “complete” run on this layout. */
    static QStringList requiredKeyIds(const KeyboardLayoutOptions &options);
};

} // namespace lc