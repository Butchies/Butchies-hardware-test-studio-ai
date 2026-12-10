cmake_minimum_required(VERSION 3.21)
project(HtsSetup LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
qt_standard_project_setup()

qt_add_executable(HtsSetup WIN32 main.cpp installer.h installer.cpp)
qt_add_qml_module(HtsSetup URI HTSSetup VERSION 1.0 QML_FILES qml/Setup.qml)
target_link_libraries(HtsSetup PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
if(MSVC)
    target_link_options(HtsSetup PRIVATE
        "/MANIFEST:EMBED" "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'")
endif()

if(WIN32)
    # Kleiner Starter ohne Qt (statische Laufzeit): wird mit den Nutzdaten zur einzelnen Setup-EXE
    add_executable(HtsStub WIN32 stub.cpp)
    set_property(TARGET HtsStub PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    target_compile_definitions(HtsStub PRIVATE UNICODE _UNICODE)
    if(MSVC)
        target_link_options(HtsStub PRIVATE
            "/MANIFEST:EMBED" "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'")
    endif()
endif()
