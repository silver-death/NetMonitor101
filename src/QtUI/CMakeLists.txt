# NetMonitorQt -- modern Qt 6 frontend. Reuses the backend static libs.

qt_standard_project_setup()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

qt_add_executable(NetMonitorQt WIN32
    main.cpp

    theme/Theme.h
    theme/Theme.cpp
    theme/ThemeManager.h
    theme/ThemeManager.cpp

    util/SvgIconProvider.h
    util/SvgIconProvider.cpp
    util/AppIconProvider.h
    util/AppIconProvider.cpp
    util/FlagProvider.h
    util/FlagProvider.cpp
    util/GeoIp.h
    util/GeoIp.cpp
    util/CircleFlagProvider.h
    util/CircleFlagProvider.cpp
    util/FormatUtils.h

    widgets/IconButton.h        widgets/IconButton.cpp
    widgets/NavButton.h         widgets/NavButton.cpp
    widgets/Sidebar.h           widgets/Sidebar.cpp
    widgets/TitleBar.h          widgets/TitleBar.cpp
    widgets/Card.h              widgets/Card.cpp
    widgets/SearchBox.h         widgets/SearchBox.cpp
    widgets/StatusBar.h         widgets/StatusBar.cpp
    widgets/GraphWidget.h       widgets/GraphWidget.cpp
    widgets/DataTable.h         widgets/DataTable.cpp
    widgets/TableRowDelegate.h  widgets/TableRowDelegate.cpp
    widgets/StatColumn.h        widgets/StatColumn.cpp
    widgets/GaugeWidget.h       widgets/GaugeWidget.cpp
    widgets/MeterBar.h          widgets/MeterBar.cpp
    widgets/SegmentedControl.h  widgets/SegmentedControl.cpp
    widgets/TopTabButton.h      widgets/TopTabButton.cpp
    widgets/TopNav.h            widgets/TopNav.cpp
    widgets/WorldMapWidget.h    widgets/WorldMapWidget.cpp
    widgets/GlassBackground.h   widgets/GlassBackground.cpp
    widgets/ToggleSwitch.h      widgets/ToggleSwitch.cpp

    models/ConnectionTableModel.h  models/ConnectionTableModel.cpp
    models/AppTableModel.h      models/AppTableModel.cpp
    models/AppConnModel.h       models/AppConnModel.cpp
    controllers/DashboardData.h
    controllers/MonitorController.h controllers/MonitorController.cpp
    controllers/FirewallStatusQuery.h controllers/FirewallStatusQuery.cpp
    controllers/VirusTotalScanner.h controllers/VirusTotalScanner.cpp

    pages/Page.h                pages/Page.cpp
    pages/DashboardPage.h       pages/DashboardPage.cpp
    pages/ConnectionsPage.h     pages/ConnectionsPage.cpp
    pages/ApplicationsPage.h    pages/ApplicationsPage.cpp
    pages/NetworkPage.h         pages/NetworkPage.cpp
    pages/FirewallPage.h        pages/FirewallPage.cpp
    pages/AlertsPage.h          pages/AlertsPage.cpp
    pages/SettingsPage.h        pages/SettingsPage.cpp
    pages/PlaceholderPage.h     pages/PlaceholderPage.cpp

    app/MainWindow.h            app/MainWindow.cpp

    ${CMAKE_SOURCE_DIR}/resources/qt/resources.qrc
)

target_include_directories(NetMonitorQt PRIVATE ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(NetMonitorQt
    PRIVATE
        Qt6::Widgets
        Qt6::Svg
        Qt6::Network
        netmon_utils
        netmon_logger
        netmon_core
        netmon_process
        netmon_network
        iphlpapi
        ws2_32
        dwmapi
        shell32
        ole32
        oleaut32
)

set_target_properties(NetMonitorQt PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin/Debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin/Release"
)

# Always run elevated: without admin, OpenProcess() cannot resolve exe paths
# for services/SYSTEM processes, so their rows lack icons and the open/scan
# actions. The embedded UAC manifest makes Windows prompt at launch.
if(MSVC)
    set_property(TARGET NetMonitorQt APPEND_STRING PROPERTY LINK_FLAGS
        " /MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\"")
endif()
