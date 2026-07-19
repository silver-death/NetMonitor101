#pragma once

// Interfaces for future networking features. Only the contracts exist here
// -- see NetworkStubs.h for the current (empty) implementations. Real
// implementations (IP Helper active connection enumeration, WFP-based
// packet inspection, etc.) plug in later behind these same interfaces.

#include "Network/NetworkTypes.h"

#include <vector>

namespace netmon {

class IConnectionMonitor {
public:
    virtual ~IConnectionMonitor() = default;
    virtual bool Start() = 0;
    virtual void Stop() = 0;
    virtual bool IsRunning() const = 0;
    virtual std::vector<ConnectionInfo> GetActiveConnections() const = 0;
};

class IBandwidthMonitor {
public:
    virtual ~IBandwidthMonitor() = default;
    virtual bool Start() = 0;
    virtual void Stop() = 0;
    virtual bool IsRunning() const = 0;
    virtual std::vector<BandwidthSample> GetRecentSamples() const = 0;
};

class IDnsMonitor {
public:
    virtual ~IDnsMonitor() = default;
    virtual bool Start() = 0;
    virtual void Stop() = 0;
    virtual bool IsRunning() const = 0;
    virtual std::vector<DnsQueryInfo> GetRecentQueries() const = 0;
};

class IFirewallMonitor {
public:
    virtual ~IFirewallMonitor() = default;
    virtual bool Start() = 0;
    virtual void Stop() = 0;
    virtual bool IsRunning() const = 0;
    virtual std::vector<FirewallRuleInfo> GetRules() const = 0;
};

class IPacketInspector {
public:
    virtual ~IPacketInspector() = default;
    virtual bool Start() = 0;
    virtual void Stop() = 0;
    virtual bool IsRunning() const = 0;
    virtual std::vector<PacketInfo> GetRecentPackets() const = 0;
};

} // namespace netmon
