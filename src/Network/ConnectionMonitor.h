#pragma once

#include "Logger/Logger.h"
#include "Network/Interfaces.h"

namespace netmon {

// Real active-connection enumeration built on the Windows IP Helper API
// (GetExtendedTcpTable / GetExtendedUdpTable). Covers TCP and UDP over
// both IPv4 and IPv6, and reports the owning process id for each entry.
//
// This is a pull-based monitor: it holds no background thread of its own.
// GetActiveConnections() takes a fresh snapshot each call; the polling
// cadence is driven by the Application's monitor thread.
class ConnectionMonitor : public IConnectionMonitor {
public:
    explicit ConnectionMonitor(Logger& logger) : logger_(logger) {}

    bool Start() override;
    void Stop() override;
    bool IsRunning() const override;
    std::vector<ConnectionInfo> GetActiveConnections() const override;

private:
    void CollectTcp(std::vector<ConnectionInfo>& out, bool ipv6) const;
    void CollectUdp(std::vector<ConnectionInfo>& out, bool ipv6) const;

    Logger& logger_;
    bool running_ = false;
};

} // namespace netmon
