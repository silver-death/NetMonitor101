#pragma once

#include <QString>

namespace netmon::ui {

// Live snapshot of the Windows Firewall configuration, queried through the
// INetFwPolicy2 COM interface. Read-only: NetMonitor reports the firewall
// state but does not modify rules (rule editing needs elevation; roadmap).
//
// TODO: fold into the backend Network module behind IFirewallMonitor once
// rule management lands.
struct FirewallStatus {
    bool queried = false;    // false => COM query failed
    bool domainEnabled = false;
    bool privateEnabled = false;
    bool publicEnabled = false;
    int ruleCount = 0;
    int enabledRuleCount = 0;
};

FirewallStatus QueryFirewallStatus();

} // namespace netmon::ui
