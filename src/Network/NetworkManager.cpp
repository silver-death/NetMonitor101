#include "Network/NetworkManager.h"

#include "Network/ConnectionMonitor.h"
#include "Network/NetworkStubs.h"

namespace netmon {

NetworkManager::NetworkManager(Logger& logger, EventDispatcher& dispatcher)
    : logger_(logger),
      dispatcher_(dispatcher),
      // Fully qualified: inside NetworkManager, the unqualified name
      // ConnectionMonitor would resolve to the accessor method below,
      // not the concrete type.
      connectionMonitor_(std::make_unique<netmon::ConnectionMonitor>(logger)),
      bandwidthMonitor_(std::make_unique<BandwidthMonitorStub>(logger)),
      dnsMonitor_(std::make_unique<DnsMonitorStub>(logger)),
      firewallMonitor_(std::make_unique<FirewallMonitorStub>(logger)),
      packetInspector_(std::make_unique<PacketInspectorStub>(logger)) {}

bool NetworkManager::Initialize() {
    // Connection monitoring is a real implementation; the remaining
    // monitors are still placeholder stubs.
    connectionMonitor_->Start();
    logger_.Info("NetworkManager initialized (connection monitor active)");
    return true;
}

void NetworkManager::Shutdown() {
    connectionMonitor_->Stop();
    bandwidthMonitor_->Stop();
    dnsMonitor_->Stop();
    firewallMonitor_->Stop();
    packetInspector_->Stop();
}

IConnectionMonitor& NetworkManager::ConnectionMonitor() noexcept { return *connectionMonitor_; }
IBandwidthMonitor& NetworkManager::BandwidthMonitor() noexcept { return *bandwidthMonitor_; }
IDnsMonitor& NetworkManager::DnsMonitor() noexcept { return *dnsMonitor_; }
IFirewallMonitor& NetworkManager::FirewallMonitor() noexcept { return *firewallMonitor_; }
IPacketInspector& NetworkManager::PacketInspector() noexcept { return *packetInspector_; }

} // namespace netmon
