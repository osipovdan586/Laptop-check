#pragma once

#include <QString>
#include <QVector>
#include <optional>

namespace lc {

enum class KeyTestSource {
    None,
    AutomaticallyDetected,
    UserReported
};

inline QString keyTestSourceLabel(KeyTestSource source)
{
    switch (source) {
    case KeyTestSource::AutomaticallyDetected:
        return QStringLiteral("AUTOMATICALLY_DETECTED");
    case KeyTestSource::UserReported:
        return QStringLiteral("USER_REPORTED");
    case KeyTestSource::None:
        return QStringLiteral("NONE");
    }
    return QStringLiteral("NONE");
}

struct KeyboardPhysicalKey {
    QString id;
    QString label;
    quint8 scanCode = 0;
    bool extended = false;
    quint32 virtualKey = 0;
    int qtKey = 0;
    QVector<int> altQtKeys;
    bool required = true;
};

class KeyboardMap {
public:
    static QVector<KeyboardPhysicalKey> allKeys();
    static std::optional<KeyboardPhysicalKey> resolve(quint32 scanCode,
                                                      bool extended,
                                                      quint32 virtualKey,
                                                      int qtKey);
};

} // namespace lc
