cmake_minimum_required(VERSION 3.21)

project(LaptopCheck VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg Multimedia MultimediaWidgets Network)

qt_standard_project_setup()

set(LAPTOPCHECK_SOURCES
    src/app/main.cpp

    src/core/Types.cpp
    src/core/Types.h

    src/HardwareInfo/WmiClient.cpp
    src/HardwareInfo/WmiClient.h
    src/HardwareInfo/HardwareInfo.cpp
    src/HardwareInfo/HardwareInfo.h
    src/HardwareInfo/PnpEnumerator.cpp
    src/HardwareInfo/PnpEnumerator.h
    src/HardwareInventory/HardwareInventory.cpp
    src/HardwareInventory/HardwareInventory.h

    src/BatteryDiagnostics/BatteryDiagnostics.cpp
    src/BatteryDiagnostics/BatteryDiagnostics.h
    src/BatteryDiagnostics/BatteryHealth.cpp
    src/BatteryDiagnostics/BatteryHealth.h
    src/StorageDiagnostics/StorageDiagnostics.cpp
    src/StorageDiagnostics/StorageDiagnostics.h
    src/CpuDiagnostics/CpuDiagnostics.cpp
    src/CpuDiagnostics/CpuDiagnostics.h
    src/GpuDiagnostics/GpuDiagnostics.cpp
    src/GpuDiagnostics/GpuDiagnostics.h
    src/MemoryDiagnostics/MemoryDiagnostics.cpp
    src/MemoryDiagnostics/MemoryDiagnostics.h
    src/DisplayTests/DisplayTests.cpp
    src/DisplayTests/DisplayTests.h
    src/KeyboardTests/KeyboardTests.cpp
    src/KeyboardTests/KeyboardTests.h
    src/KeyboardTests/KeyboardMap.cpp
    src/KeyboardTests/KeyboardMap.h
    src/KeyboardTests/KeyboardLayout.cpp
    src/KeyboardTests/KeyboardLayout.h
    src/KeyboardTests/KeyboardRawInput.cpp
    src/KeyboardTests/KeyboardRawInput.h
    src/AudioTests/AudioTests.cpp
    src/AudioTests/AudioTests.h
    src/PhysicalInspection/PhysicalInspection.cpp
    src/PhysicalInspection/PhysicalInspection.h

    src/DiagnosticEngine/IDiagnosticModule.h
    src/DiagnosticEngine/GuidedModule.cpp
    src/DiagnosticEngine/GuidedModule.h
    src/DiagnosticEngine/ModuleRegistry.cpp
    src/DiagnosticEngine/ModuleRegistry.h
    src/DiagnosticEngine/DiagnosticSession.cpp
    src/DiagnosticEngine/DiagnosticSession.h
    src/DiagnosticEngine/DiagnosticEngine.cpp
    src/DiagnosticEngine/DiagnosticEngine.h
    src/DiagnosticEngine/OverviewModule.cpp
    src/DiagnosticEngine/OverviewModule.h
    src/DiagnosticEngine/BiosModule.cpp
    src/DiagnosticEngine/BiosModule.h
    src/DiagnosticEngine/CoolingModule.cpp
    src/DiagnosticEngine/CoolingModule.h
    src/DiagnosticEngine/CameraModule.cpp
    src/DiagnosticEngine/CameraModule.h
    src/DiagnosticEngine/TouchpadModule.cpp
    src/DiagnosticEngine/TouchpadModule.h
    src/DiagnosticEngine/DeviceProfile.cpp
    src/DiagnosticEngine/DeviceProfile.h

    src/NetworkDiagnostics/NetworkDiagnostics.cpp
    src/NetworkDiagnostics/NetworkDiagnostics.h
    src/WindowsDiagnostics/WindowsDiagnostics.cpp
    src/WindowsDiagnostics/WindowsDiagnostics.h
    src/HardwareComparison/HardwareComparison.cpp
    src/HardwareComparison/HardwareComparison.h
    src/HealthAnalyzer/HealthAnalyzer.cpp
    src/HealthAnalyzer/HealthAnalyzer.h
    src/HardwareTier/HardwareTier.cpp
    src/HardwareTier/HardwareTier.h
    src/HardwareTier/HardwareTierAnalyzer.cpp
    src/HardwareTier/HardwareTierUpdater.cpp
    src/HardwareTier/HardwareTierUpdater.h
    src/ManualDiagnostics/ManualDiagnostics.cpp
    src/ManualDiagnostics/ManualDiagnostics.h

    src/ReportGenerator/ReportGenerator.cpp
    src/ReportGenerator/ReportGenerator.h
    src/Settings/AppSettings.cpp
    src/Settings/AppSettings.h
    src/TestHistory/TestHistory.cpp
    src/TestHistory/TestHistory.h
    src/i18n/I18n.cpp
    src/i18n/I18n.h

    src/UI/Theme.cpp
    src/UI/Theme.h
    src/UI/UiIcons.cpp
    src/UI/UiIcons.h
    src/UI/MainWindow.cpp
    src/UI/MainWindow.h
    src/UI/pages/HomePage.cpp
    src/UI/pages/HomePage.h
    src/UI/pages/WelcomePage.cpp
    src/UI/pages/WelcomePage.h
    src/UI/pages/SectionsPage.cpp
    src/UI/pages/SectionsPage.h
    src/UI/pages/WizardPage.cpp
    src/UI/pages/WizardPage.h
    src/UI/pages/HardwareInfoPage.cpp
    src/UI/pages/HardwareInfoPage.h
    src/UI/pages/HistoryPage.cpp
    src/UI/pages/HistoryPage.h
    src/UI/pages/SettingsPage.cpp
    src/UI/pages/SettingsPage.h
    src/UI/pages/ReportPage.cpp
    src/UI/pages/ReportPage.h
    src/UI/pages/ManualPage.cpp
    src/UI/pages/ManualPage.h
    src/UI/pages/ComponentsPage.cpp
    src/UI/pages/ComponentsPage.h
    src/UI/widgets/AppSidebar.cpp
    src/UI/widgets/AppSidebar.h
    src/UI/widgets/UiCard.cpp
    src/UI/widgets/UiCard.h
    src/UI/widgets/MetricTile.cpp
    src/UI/widgets/MetricTile.h
    src/UI/widgets/PageHeader.cpp
    src/UI/widgets/PageHeader.h
    src/UI/widgets/ScanRow.cpp
    src/UI/widgets/ScanRow.h
    src/UI/widgets/GradeBar.cpp
    src/UI/widgets/GradeBar.h
    src/UI/widgets/AudioProbe.cpp
    src/UI/widgets/AudioProbe.h
    src/UI/widgets/CameraPreview.cpp
    src/UI/widgets/CameraPreview.h
    src/UI/widgets/StatusBadge.cpp
    src/UI/widgets/StatusBadge.h
    src/UI/widgets/KeyboardWidget.cpp
    src/UI/widgets/KeyboardWidget.h
    src/UI/widgets/DisplayTestWindow.cpp
    src/UI/widgets/DisplayTestWindow.h
    src/UI/widgets/TouchpadPad.cpp
    src/UI/widgets/TouchpadPad.h

    resources/laptopcheck.qrc
)

qt_add_executable(LaptopCheck WIN32 ${LAPTOPCHECK_SOURCES})

target_include_directories(LaptopCheck PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheck PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Svg
    Qt6::Multimedia
    Qt6::MultimediaWidgets
    Qt6::Network
)

if(WIN32)
    target_link_libraries(LaptopCheck PRIVATE
        ole32
        oleaut32
        wbemuuid
        setupapi
        uuid
        propsys
        dxgi
        powrprof
        user32
        gdi32
    )
    target_compile_definitions(LaptopCheck PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

set_target_properties(LaptopCheck PROPERTIES
    OUTPUT_NAME "LaptopCheck"
    WIN32_EXECUTABLE TRUE
)

install(TARGETS LaptopCheck RUNTIME DESTINATION bin)

enable_testing()

qt_add_executable(LaptopCheckScoringTests
    tests/ScoringTests.cpp
    src/core/Types.cpp
    src/core/Types.h
    src/DiagnosticEngine/DeviceProfile.cpp
    src/DiagnosticEngine/DeviceProfile.h
    src/HealthAnalyzer/HealthAnalyzer.cpp
    src/HealthAnalyzer/HealthAnalyzer.h
    src/DiagnosticEngine/IDiagnosticModule.h
    src/DiagnosticEngine/DiagnosticSession.cpp
    src/DiagnosticEngine/DiagnosticSession.h
    src/ManualDiagnostics/ManualDiagnostics.cpp
    src/ManualDiagnostics/ManualDiagnostics.h
)

target_include_directories(LaptopCheckScoringTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckScoringTests PRIVATE Qt6::Core)

set_target_properties(LaptopCheckScoringTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckScoringTests COMMAND LaptopCheckScoringTests)

qt_add_executable(LaptopCheckTierTests
    tests/TierTests.cpp
    src/core/Types.cpp
    src/core/Types.h
    src/HardwareTier/HardwareTier.cpp
    src/HardwareTier/HardwareTier.h
    src/HardwareTier/HardwareTierAnalyzer.cpp
)

target_include_directories(LaptopCheckTierTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckTierTests PRIVATE Qt6::Core)

set_target_properties(LaptopCheckTierTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckTierTests COMMAND LaptopCheckTierTests)

qt_add_executable(LaptopCheckAccuracyTests
    tests/AccuracyTests.cpp
    src/core/Types.cpp
    src/core/Types.h
    src/HardwareTier/HardwareTier.cpp
    src/HardwareTier/HardwareTier.h
    src/HardwareTier/HardwareTierAnalyzer.cpp
    src/HardwareComparison/HardwareComparison.cpp
    src/HardwareComparison/HardwareComparison.h
)

target_include_directories(LaptopCheckAccuracyTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckAccuracyTests PRIVATE Qt6::Core)

set_target_properties(LaptopCheckAccuracyTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckAccuracyTests COMMAND LaptopCheckAccuracyTests)

qt_add_executable(LaptopCheckInventoryTests
    tests/InventoryTests.cpp
    src/core/Types.cpp
    src/core/Types.h
    src/HardwareInventory/HardwareInventory.cpp
    src/HardwareInventory/HardwareInventory.h
    src/HardwareTier/HardwareTier.cpp
    src/HardwareTier/HardwareTier.h
    src/HardwareTier/HardwareTierAnalyzer.cpp
)

target_include_directories(LaptopCheckInventoryTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckInventoryTests PRIVATE Qt6::Core)

set_target_properties(LaptopCheckInventoryTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckInventoryTests COMMAND LaptopCheckInventoryTests)

qt_add_executable(LaptopCheckLiveInventoryTests
    tests/LiveInventoryTests.cpp
    src/core/Types.cpp
    src/core/Types.h
    src/HardwareInfo/WmiClient.cpp
    src/HardwareInfo/WmiClient.h
    src/HardwareInfo/HardwareInfo.cpp
    src/HardwareInfo/HardwareInfo.h
    src/BatteryDiagnostics/BatteryHealth.cpp
    src/BatteryDiagnostics/BatteryHealth.h
    src/HardwareInfo/PnpEnumerator.cpp
    src/HardwareInfo/PnpEnumerator.h
    src/HardwareInventory/HardwareInventory.cpp
    src/HardwareInventory/HardwareInventory.h
    src/HardwareTier/HardwareTier.cpp
    src/HardwareTier/HardwareTier.h
    src/HardwareTier/HardwareTierAnalyzer.cpp
    resources/laptopcheck.qrc
)

target_include_directories(LaptopCheckLiveInventoryTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckLiveInventoryTests PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Multimedia
)

if(WIN32)
    target_link_libraries(LaptopCheckLiveInventoryTests PRIVATE
        ole32
        oleaut32
        wbemuuid
        setupapi
        uuid
        propsys
        dxgi
        powrprof
        user32
        gdi32
    )
    target_compile_definitions(LaptopCheckLiveInventoryTests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

set_target_properties(LaptopCheckLiveInventoryTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckLiveInventoryTests COMMAND LaptopCheckLiveInventoryTests)

qt_add_executable(LaptopCheckBatteryHealthTests
    tests/BatteryHealthTests.cpp
    src/core/Types.cpp
    src/core/Types.h
    src/BatteryDiagnostics/BatteryHealth.cpp
    src/BatteryDiagnostics/BatteryHealth.h
)

target_include_directories(LaptopCheckBatteryHealthTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckBatteryHealthTests PRIVATE Qt6::Core)

set_target_properties(LaptopCheckBatteryHealthTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckBatteryHealthTests COMMAND LaptopCheckBatteryHealthTests)

qt_add_executable(LaptopCheckKeyboardTests
    tests/KeyboardMapTests.cpp
    src/KeyboardTests/KeyboardMap.cpp
    src/KeyboardTests/KeyboardMap.h
    src/KeyboardTests/KeyboardLayout.cpp
    src/KeyboardTests/KeyboardLayout.h
    src/i18n/I18n.cpp
    src/i18n/I18n.h
)

target_include_directories(LaptopCheckKeyboardTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckKeyboardTests PRIVATE Qt6::Core Qt6::Gui)

set_target_properties(LaptopCheckKeyboardTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckKeyboardTests COMMAND LaptopCheckKeyboardTests)

qt_add_executable(LaptopCheckDeviceProfileTests
    tests/DeviceProfileTests.cpp
    src/core/Types.cpp
    src/core/Types.h
    src/DiagnosticEngine/DeviceProfile.cpp
    src/DiagnosticEngine/DeviceProfile.h
)

target_include_directories(LaptopCheckDeviceProfileTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(LaptopCheckDeviceProfileTests PRIVATE Qt6::Core)

set_target_properties(LaptopCheckDeviceProfileTests PROPERTIES
    WIN32_EXECUTABLE FALSE
)

add_test(NAME LaptopCheckDeviceProfileTests COMMAND LaptopCheckDeviceProfileTests)
