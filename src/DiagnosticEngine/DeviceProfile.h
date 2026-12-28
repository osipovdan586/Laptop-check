#pragma once

#include "core/Types.h"

namespace lc {

class DeviceProfile {
public:
    static bool includeAutomatic(DeviceType type, const QString &moduleId, const HardwareSnapshot &hardware);
    static bool includeManual(DeviceType type, const QString &testId, const HardwareSnapshot &hardware);
    static DeviceType inferredType(const HardwareSnapshot &hardware);
    static QString mismatchWarning(DeviceType selected, const HardwareSnapshot &hardware);
};

} // namespace lc
