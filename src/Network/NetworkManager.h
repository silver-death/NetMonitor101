#pragma once

#include "Core/EventDispatcher.h"
#include "Logger/Logger.h"
#include "Network/Interfaces.h"

#include <memory>

namespace netmon {

// Owns the (currently stub) monitor components and exposes them by
// interface reference. Consumers (UI, future features) code against
// IConnectionMonitor/etc. and never see the stub types directly, so
// swapping in real implementations later is a NetworkManager-only change.
class NetworkManager {
public:
    NetworkManager(Logger& logger, EventDispatcher& dispatcher);

    bool Initialize();
    void Shutdown();

    IConnectionMonitor& ConnectionMonitor() noexcept;
    IBandwidthMonitor& BandwidthMonitor() noexcept;
    IDnsMonitor& DnsMonitor() noexcept;
    IFirewallMonitor& FirewallMonitor() noexcept;
    IPacketInspector& PacketInspector() noexcept;

private:
    Logger& logger_;
    EventDispatcher& dispatcher_;

    std::unique_ptr<IConnectionMonitor> connectionMonitor_;
    std::unique_ptr<IBandwidthMonitor> bandwidthMonitor_;
    std::unique_ptr<IDnsMonitor> dnsMonitor_;
    std::unique_ptr<IFirewallMonitor> firewallMonitor_;
    std::unique_ptr<IPacketInspector> packetInspector_;
};

} // namespace netmon
