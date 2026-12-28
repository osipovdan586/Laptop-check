#pragma once

#include "core/Types.h"

namespace lc {

class HardwareComparison {
public:
    ComparisonReport compare(const ClaimedSpecs &claimed, const HardwareSnapshot &hardware) const;
};

} // namespace lc
