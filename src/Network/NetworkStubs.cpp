#include "Network/NetworkStubs.h"

namespace netmon {

bool ConnectionMonitorStub::Start() {
    logger_.Debug("ConnectionMonitorStub::Start (not yet implemented)");
    running_ = true;
    return true;
}
void ConnectionMonitorStub::Stop() { running_ = false; }
bool ConnectionMonitorStub::IsRunning() const { return running_; }
std::vector<ConnectionInfo> ConnectionMonitorStub::GetActiveConnections() const { return {}; }

bool BandwidthMonitorStub::Start() {
    logger_.Debug("BandwidthMonitorStub::Start (not yet implemented)");
    running_ = true;
    return true;
}
void BandwidthMonitorStub::Stop() { running_ = false; }
bool BandwidthMonitorStub::IsRunning() const { return running_; }
std::vector<BandwidthSample> BandwidthMonitorStub::GetRecentSamples() const { return {}; }

bool DnsMonitorStub::Start() {
    logger_.Debug("DnsMonitorStub::Start (not yet implemented)");
    running_ = true;
    return true;
}
void DnsMonitorStub::Stop() { running_ = false; }
bool DnsMonitorStub::IsRunning() const { return running_; }
std::vector<DnsQueryInfo> DnsMonitorStub::GetRecentQueries() const { return {}; }

bool FirewallMonitorStub::Start() {
    logger_.Debug("FirewallMonitorStub::Start (not yet implemented)");
    running_ = true;
    return true;
}
void FirewallMonitorStub::Stop() { running_ = false; }
bool FirewallMonitorStub::IsRunning() const { return running_; }
std::vector<FirewallRuleInfo> FirewallMonitorStub::GetRules() const { return {}; }

bool PacketInspectorStub::Start() {
    logger_.Debug("PacketInspectorStub::Start (not yet implemented)");
    running_ = true;
    return true;
}
void PacketInspectorStub::Stop() { running_ = false; }
bool PacketInspectorStub::IsRunning() const { return running_; }
std::vector<PacketInfo> PacketInspectorStub::GetRecentPackets() const { return {}; }

} // namespace netmon
