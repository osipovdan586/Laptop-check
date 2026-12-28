#include "DiagnosticEngine/ModuleRegistry.h"

#include "AudioTests/AudioTests.h"
#include "BatteryDiagnostics/BatteryDiagnostics.h"
#include "CpuDiagnostics/CpuDiagnostics.h"
#include "DiagnosticEngine/OverviewModule.h"
#include "DisplayTests/DisplayTests.h"
#include "GpuDiagnostics/GpuDiagnostics.h"
#include "KeyboardTests/KeyboardTests.h"
#include "MemoryDiagnostics/MemoryDiagnostics.h"
#include "NetworkDiagnostics/NetworkDiagnostics.h"
#include "PhysicalInspection/PhysicalInspection.h"
#include "StorageDiagnostics/StorageDiagnostics.h"
#include "WindowsDiagnostics/WindowsDiagnostics.h"

namespace lc {

ModuleRegistry::ModuleRegistry()
{
    m_modules.emplace_back(std::make_unique<OverviewModule>());
    m_modules.emplace_back(std::make_unique<CpuDiagnostics>());
    m_modules.emplace_back(std::make_unique<MemoryDiagnostics>());
    m_modules.emplace_back(std::make_unique<StorageDiagnostics>());
    m_modules.emplace_back(std::make_unique<BatteryDiagnostics>());
    m_modules.emplace_back(std::make_unique<DisplayTests>());
    m_modules.emplace_back(std::make_unique<KeyboardTests>());
    m_modules.emplace_back(std::make_unique<TouchpadModule>());
    m_modules.emplace_back(std::make_unique<PortInspection>());
    m_modules.emplace_back(std::make_unique<CoolingModule>());
    m_modules.emplace_back(std::make_unique<GpuDiagnostics>());
    m_modules.emplace_back(std::make_unique<AudioTests>());
    m_modules.emplace_back(std::make_unique<CameraModule>());
    m_modules.emplace_back(std::make_unique<NetworkDiagnostics>());
    m_modules.emplace_back(std::make_unique<WindowsDiagnostics>());
    m_modules.emplace_back(std::make_unique<PhysicalInspection>());
    m_modules.emplace_back(std::make_unique<BiosModule>());
}

IDiagnosticModule *ModuleRegistry::find(const QString &id) const
{
    for (const auto &module : m_modules) {
        if (module->id() == id) {
            return module.get();
        }
    }
    return nullptr;
}

QStringList ModuleRegistry::ids() const
{
    QStringList result;
    for (const auto &module : m_modules) {
        result << module->id();
    }
    return result;
}

} // namespace lc
