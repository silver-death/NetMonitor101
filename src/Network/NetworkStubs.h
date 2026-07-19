#pragma once

// Placeholder implementations of the Network interfaces. They track a
// running/stopped flag and log that they were invoked, but perform no
// actual monitoring, capture, or inspection -- that is deliberately future
// work (see README roadmap). NetworkManager owns one of each.

#include "Logger/Logger.h"
#include "Network/Interfaces.h"

namespace netmon {

class ConnectionMonitorStub : public IConnectionMonitor {
public:
    explicit ConnectionMonitorStub(Logger& logger) : logger_(logger) {}

    bool Start() override;
    void Stop() override;
    bool IsRunning() const override;
    std::vector<ConnectionInfo> GetActiveConnections() const override;

private:
    Logger& logger_;
    bool running_ = false;
};

class BandwidthMonitorStub : public IBandwidthMonitor {
public:
    explicit BandwidthMonitorStub(Logger& logger) : logger_(logger) {}

    bool Start() override;
    void Stop() override;
    bool IsRunning() const override;
    std::vector<BandwidthSample> GetRecentSamples() const override;

private:
    Logger& logger_;
    bool running_ = false;
};

class DnsMonitorStub : public IDnsMonitor {
public:
    explicit DnsMonitorStub(Logger& logger) : logger_(logger) {}

    bool Start() override;
    void Stop() override;
    bool IsRunning() const override;
    std::vector<DnsQueryInfo> GetRecentQueries() const override;

private:
    Logger& logger_;
    bool running_ = false;
};

class FirewallMonitorStub : public IFirewallMonitor {
public:
    explicit FirewallMonitorStub(Logger& logger) : logger_(logger) {}

    bool Start() override;
    void Stop() override;
    bool IsRunning() const override;
    std::vector<FirewallRuleInfo> GetRules() const override;

private:
    Logger& logger_;
    bool running_ = false;
};

class PacketInspectorStub : public IPacketInspector {
public:
    explicit PacketInspectorStub(Logger& logger) : logger_(logger) {}

    bool Start() override;
    void Stop() override;
    bool IsRunning() const override;
    std::vector<PacketInfo> GetRecentPackets() const override;

private:
    Logger& logger_;
    bool running_ = false;
};

} // namespace netmon
