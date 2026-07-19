cmake_minimum_required(VERSION 3.20)

project(NetMonitor LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "NetMonitor only supports Windows.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# All modules and the app target resolve headers relative to src/,
# e.g. #include "Core/EventDispatcher.h". resources/ holds shared
# resource IDs (resource.h) used by both app.rc and the UI module.
include_directories(${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/resources)

add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
endif()

# Modules, lowest layer first. Each defines one static library target.
add_subdirectory(src/Utils)
add_subdirectory(src/Logger)
add_subdirectory(src/Core)
add_subdirectory(src/Process)
add_subdirectory(src/Network)
add_subdirectory(src/UI)

add_executable(NetMonitor
    src/main.cpp
    src/App/Application.h
    src/App/Application.cpp
    resources/app.rc
)

target_link_libraries(NetMonitor
    PRIVATE
        netmon_utils
        netmon_logger
        netmon_core
        netmon_process
        netmon_network
        netmon_ui
        iphlpapi
        ws2_32
)

set_target_properties(NetMonitor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin/Debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin/Release"
)

# ---------------------------------------------------------------------------
# Optional Qt 6 frontend (NetMonitorQt). Built only when Qt 6 is available,
# so the core Win32 build above never depends on Qt being installed. The Qt
# UI reuses the same backend static libraries (core/network/process).
# ---------------------------------------------------------------------------
find_package(Qt6 COMPONENTS Widgets Svg Network QUIET)

if(Qt6_FOUND)
    message(STATUS "Qt6 found (${Qt6_VERSION}) -- building NetMonitorQt frontend")
    add_subdirectory(src/QtUI)
else()
    message(STATUS "Qt6 not found -- skipping NetMonitorQt frontend "
                   "(configure with -DCMAKE_PREFIX_PATH=<qt>/lib/cmake to enable)")
endif()
