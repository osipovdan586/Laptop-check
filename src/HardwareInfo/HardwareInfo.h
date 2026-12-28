#pragma once

#include "core/Types.h"

namespace lc {

class HardwareInfo {
public:
    HardwareSnapshot collect() const;
    HardwareSnapshot collectSystem() const;
    static QVector<DisplaySnapshot> collectDisplays();

private:
    void fillIdentity(HardwareSnapshot &snapshot) const;
    void fillCpu(HardwareSnapshot &snapshot) const;
    void fillMemory(HardwareSnapshot &snapshot) const;
    void fillGpu(HardwareSnapshot &snapshot) const;
    void fillStorage(HardwareSnapshot &snapshot) const;
    void fillBattery(HardwareSnapshot &snapshot) const;
    void fillDisplaysNative(HardwareSnapshot &snapshot) const;
    void fillNetwork(HardwareSnapshot &snapshot) const;
    void fillAudio(HardwareSnapshot &snapshot) const;
    void fillPeripherals(HardwareSnapshot &snapshot) const;
    void fillThermal(HardwareSnapshot &snapshot) const;
    void fillWindowsHealth(HardwareSnapshot &snapshot) const;
};

} // namespace lc
