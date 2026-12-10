cmake_minimum_required(VERSION 3.21)
project(ButchiesHardwareTestStudio VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Sql Network)

qt_add_executable(HardwareTestStudio WIN32
    src/main.cpp
    src/common.h src/common.cpp
    src/database.h src/database.cpp
    src/hardwareinfo.h src/hardwareinfo.cpp
    src/sensormonitor.h src/sensormonitor.cpp
    src/cpubench.h src/cpubench.cpp
    src/gpubench.h src/gpubench.cpp
    src/toolrunner.h src/toolrunner.cpp
    src/eventlogreader.h src/eventlogreader.cpp
    src/aianalyzer.h src/aianalyzer.cpp
    src/benchmarkcontroller.h src/benchmarkcontroller.cpp
    src/logcontroller.h src/logcontroller.cpp
    src/gpuscenerunner.h src/gpuscenerunner.cpp
    src/appsettings.h
    src/driverupdater.h src/driverupdater.cpp
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(HardwareTestStudio
    URI HTS
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/SideMenu.qml
        qml/GpuScene.qml
        qml/Theme.qml
        qml/Card.qml
        qml/Chip.qml
        qml/PrimaryButton.qml
        qml/TestRows.qml
        qml/SensorPanel.qml
        qml/Overlay.qml
        qml/pages/DashboardPage.qml
        qml/pages/TestPage.qml
        qml/pages/LogsPage.qml
        qml/pages/HistoryPage.qml
        qml/pages/SettingsPage.qml
    RESOURCES
        shaders/scene.frag.qsb
        data/wissen.json
)

target_link_libraries(HardwareTestStudio PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Sql Qt6::Network)

if(WIN32)
    target_link_libraries(HardwareTestStudio PRIVATE dxgi)
endif()
if(MSVC)
    # Das Programm braucht Administratorrechte (Sensoren, Ereignisprotokolle, Laufwerkstests)
    target_link_options(HardwareTestStudio PRIVATE
        "/MANIFEST:EMBED" "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'")
endif()

# Animierter Installer (eigenes kleines Qt-Programm, Nutzdaten werden hinten angehängt)
option(BUILD_INSTALLER "Animierten Installer mitbauen" ON)
if(BUILD_INSTALLER)
    add_subdirectory(installer_app)
endif()
