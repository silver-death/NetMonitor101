#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace netmon {

struct AdapterInfo {
    std::wstring name;         // friendly name ("Ethernet", "Wi-Fi")
    std::wstring description;  // hardware description
    std::vector<std::wstring> ipv4Addresses;
    std::vector<std::wstring> ipv6Addresses;
    uint64_t transmitSpeedBps = 0;
    uint64_t receiveSpeedBps = 0;
    bool isUp = false;
    bool isLoopback = false;
    bool isWireless = false;
};

// Enumerates the machine's network adapters via GetAdaptersAddresses.
// Loopback and software tunnels are included; callers filter as needed.
std::vector<AdapterInfo> EnumerateAdapters();

} // namespace netmon
