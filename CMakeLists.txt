cmake_minimum_required(VERSION 3.22)

project(Melati LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(MELATI_HARDENED_RELEASE "Enable production compiler/linker hardening" OFF)
option(MELATI_LICENSE_ENFORCEMENT "Enable production server/HWID license gate" OFF)
option(MELATI_DEVELOPER_OFFLINE "Build the personal Developer Offline edition" OFF)

# An edition is chosen at build time; profiles cannot disable public licensing.
if(MELATI_DEVELOPER_OFFLINE AND MELATI_LICENSE_ENFORCEMENT)
    message(FATAL_ERROR "Developer Offline and license enforcement are mutually exclusive. Use a separate build directory and set MELATI_LICENSE_ENFORCEMENT=OFF for the developer edition.")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs)

if(MELATI_LICENSE_ENFORCEMENT)
    find_package(Qt6 REQUIRED COMPONENTS Network)
    find_package(unofficial-sodium CONFIG REQUIRED)
endif()

add_executable(Melati WIN32
    src/main.cpp
    src/resources.qrc
    src/themes/Orbit.cpp
    src/themes/Orbit.h
    src/themes/Command.cpp
    src/themes/Command.h

    src/MainWindow.h
    src/MainWindow.cpp

    src/widgets/ZoomCaptureDialog.h
    src/widgets/ZoomCaptureDialog.cpp
    src/widgets/Studio.h
    src/widgets/ScrollStepDialog.h
    src/widgets/ScrollStepDialog.cpp
    src/pages/WallFlowPage.h
    src/pages/WallFlowPage.cpp
    src/core/ScrollStep.h
    src/core/ScrollStep.cpp
    src/core/ZoomStep.h
    src/core/CustomPinch.h
    src/core/ZoomStep.cpp
    src/core/WallFlowStore.h
    src/core/WallFlowStore.cpp
    src/Theme.h
    src/UiLanguage.h
    src/UiLanguage.cpp

    src/core/AutomationConfig.h
    src/core/AutomationConfig.cpp
    src/core/UpgradeRunner.h
    src/core/UpgradeRunner.cpp
    src/core/WorkerReader.h
    src/core/WorkerReader.cpp
    src/pages/AutomationPage.h
    src/pages/AutomationPage.cpp
    src/widgets/AutomationStepsEditor.h
    src/widgets/AutomationStepsEditor.cpp

    src/core/ProfileManager.h
    src/core/ProfileManager.cpp

    src/core/AssetLibrary.h
    src/core/AssetLibrary.cpp

    src/core/VisionEngine.h
    src/core/VisionEngine.cpp

    src/core/ResourceConsensus.h
    src/core/OcrEngine.h
    src/core/OcrEngine.cpp

    src/core/GeometryStore.h
    src/core/GeometryStore.cpp

    src/core/RuntimeEngine.h
    src/core/RuntimeEngine.cpp

    src/core/BattleEngine.h
    src/core/BattleEngine.cpp

    src/core/CustomFlowStore.h
    src/core/CustomFlowStore.cpp

    src/core/BattlePopupStore.h
    src/core/BattlePopupStore.cpp

    src/core/RecoveryButtonStore.h
    src/core/RecoveryButtonStore.cpp

    src/pages/DashboardPage.h
    src/pages/DashboardPage.cpp
    src/pages/CommandDashboard.cpp

    src/pages/ConfigPage.h
    src/pages/ConfigPage.cpp

    src/core/LineupOrder.h
    src/pages/LineupPage.h
    src/pages/LineupPage.cpp

    src/pages/ToolsPage.h
    src/pages/ToolsPage.cpp

    src/widgets/ToggleSwitch.h
    src/widgets/ToggleSwitch.cpp
)

if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/logo.ico")
    target_sources(Melati PRIVATE "${CMAKE_SOURCE_DIR}/Melati.rc")
endif()

target_include_directories(Melati PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(Melati PRIVATE
    Qt6::Widgets
    ${OpenCV_LIBS}
)

if(WIN32)
    target_link_libraries(Melati PRIVATE user32)
endif()

if(MELATI_DEVELOPER_OFFLINE)
    target_compile_definitions(Melati PRIVATE MELATI_DEVELOPER_OFFLINE=1)
    set_target_properties(Melati PROPERTIES OUTPUT_NAME "MelatiDeveloper")
    message(STATUS "Melati edition: Developer Offline (no license client compiled)")
endif()

if(MELATI_LICENSE_ENFORCEMENT)
    target_sources(Melati PRIVATE
        src/license/LicenseManager.h
        src/license/LicenseManager.cpp
        src/license/LicenseDialog.h
        src/license/LicenseDialog.cpp
    )
    target_compile_definitions(Melati PRIVATE MELATI_LICENSE_ENFORCEMENT=1)
    target_link_libraries(Melati PRIVATE
        Qt6::Network
        unofficial-sodium::sodium
    )
    if(WIN32)
        target_link_libraries(Melati PRIVATE Crypt32)
    endif()
endif()


# v34 production hardening. Development builds keep this OFF so debugging remains practical.
if(MSVC)
    target_compile_options(Melati PRIVATE
        /utf-8
        $<$<CONFIG:Release>:/O2>
        $<$<CONFIG:Release>:/GS>
    )

    if(MELATI_HARDENED_RELEASE)
        include(CheckIPOSupported)
        check_ipo_supported(RESULT MELATI_IPO_SUPPORTED OUTPUT MELATI_IPO_ERROR LANGUAGES CXX)
        if(NOT MELATI_IPO_SUPPORTED)
            message(FATAL_ERROR "MELATI_HARDENED_RELEASE requires IPO/LTCG: ${MELATI_IPO_ERROR}")
        endif()

        set_property(TARGET Melati PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
        target_compile_definitions(Melati PRIVATE MELATI_HARDENED_RELEASE=1)
        target_compile_options(Melati PRIVATE
            $<$<CONFIG:Release>:/Gy>
            $<$<CONFIG:Release>:/Gw>
            $<$<CONFIG:Release>:/guard:cf>
        )
        target_link_options(Melati PRIVATE
            $<$<CONFIG:Release>:/INCREMENTAL:NO>
            $<$<CONFIG:Release>:/OPT:REF>
            $<$<CONFIG:Release>:/OPT:ICF>
            $<$<CONFIG:Release>:/DYNAMICBASE>
            $<$<CONFIG:Release>:/NXCOMPAT>
            $<$<CONFIG:Release>:/HIGHENTROPYVA>
            $<$<CONFIG:Release>:/GUARD:CF>
        )
    endif()
endif()

option(MELATI_SCROLL_TESTS "Build scroll and Wall Flow regression tests" OFF)
if(MELATI_SCROLL_TESTS)
    enable_testing()
    add_executable(MelatiScrollTests tests/scroll_tests.cpp src/resources.qrc
        src/themes/Orbit.cpp src/themes/Orbit.h
        src/themes/Command.cpp src/themes/Command.h
        src/core/ScrollStep.cpp src/core/WallFlowStore.cpp
        src/widgets/ScrollStepDialog.cpp src/pages/WallFlowPage.cpp src/UiLanguage.cpp)
    target_link_libraries(MelatiScrollTests PRIVATE Qt6::Widgets)
    if(MSVC)
        target_compile_options(MelatiScrollTests PRIVATE /utf-8)
    endif()
    add_test(NAME scroll_wall_regressions COMMAND MelatiScrollTests)
    set_tests_properties(scroll_wall_regressions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

option(MELATI_AUTOMATION_TESTS "Build isolated upgrade, worker and native UI regressions" OFF)
if(MELATI_AUTOMATION_TESTS)
    if(NOT MELATI_DEVELOPER_OFFLINE)
        message(FATAL_ERROR "Automation fixtures require MELATI_DEVELOPER_OFFLINE=ON")
    endif()
    get_target_property(MELATI_FIXTURE_SOURCES Melati SOURCES)
    list(REMOVE_ITEM MELATI_FIXTURE_SOURCES src/main.cpp)
    add_executable(MelatiAutomationTests tests/automation_tests.cpp ${MELATI_FIXTURE_SOURCES})
    target_include_directories(MelatiAutomationTests PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(MelatiAutomationTests PRIVATE Qt6::Widgets ${OpenCV_LIBS})
    target_compile_definitions(MelatiAutomationTests PRIVATE MELATI_DEVELOPER_OFFLINE=1
        MELATI_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
    if(MSVC)
        target_compile_options(MelatiAutomationTests PRIVATE /utf-8)
    endif()
endif()
