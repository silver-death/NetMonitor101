#pragma once

// Data shapes for future networking features. Nothing here is populated
// yet -- see Interfaces.h and NetworkStubs.h for the (currently empty)
// monitors that will eventually produce these.

#include <chrono>
#include <cstdint>
#include <string>

namespace netmon {

enum class TransportProtocol {
    Tcp,
    Udp,
};

struct ConnectionInfo {
    uint32_t pid = 0;
    std::wstring localAddress;
    uint16_t localPort = 0;
    std::wstring remoteAddress;
    uint16_t remotePort = 0;
    TransportProtocol protocol = TransportProtocol::Tcp;
    // TCP connection state (e.g. "ESTABLISHED", "LISTEN"). Empty for UDP.
    std::wstring state;
};

struct BandwidthSample {
    std::wstring adapterName;
    uint64_t bytesSent = 0;
    uint64_t bytesReceived = 0;
    std::chrono::system_clock::time_point timestamp;
};

struct DnsQueryInfo {
    std::wstring domain;
    std::wstring resolvedAddress;
    std::chrono::system_clock::time_point timestamp;
};

struct FirewallRuleInfo {
    std::wstring name;
    bool enabled = false;
    bool allow = false;
};

struct PacketInfo {
    std::wstring sourceAddress;
    std::wstring destinationAddress;
    uint16_t sourcePort = 0;
    uint16_t destinationPort = 0;
    TransportProtocol protocol = TransportProtocol::Tcp;
    size_t sizeBytes = 0;
};

} // namespace netmon
