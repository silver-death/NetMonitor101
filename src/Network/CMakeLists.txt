add_library(netmon_network STATIC
    NetworkTypes.h
    Interfaces.h
    NetworkStubs.h
    NetworkStubs.cpp
    ConnectionMonitor.h
    ConnectionMonitor.cpp
    AdapterEnumerator.h
    AdapterEnumerator.cpp
    NetworkManager.h
    NetworkManager.cpp
)

target_compile_features(netmon_network PUBLIC cxx_std_20)

target_link_libraries(netmon_network PUBLIC netmon_core netmon_logger netmon_utils)
# IP Helper API (connection tables) and Winsock (address formatting).
target_link_libraries(netmon_network PRIVATE iphlpapi ws2_32)
