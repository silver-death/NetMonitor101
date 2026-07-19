#pragma once

#include <string>
#include <vector>

namespace netmon {

// UI-facing, already-formatted representation of one connection row. Keeping
// the UI's data contract separate from Network/Process types means the
// window code depends only on strings it can drop straight into a ListView,
// not on the shapes of the underlying monitors.
struct ConnectionRow {
    std::wstring pid;
    std::wstring process;
    std::wstring protocol;
    std::wstring localEndpoint;
    std::wstring remoteEndpoint;
    std::wstring state;
};

// A full snapshot of what the dashboard should display at one instant.
// Application produces these; MainWindow renders them.
struct DashboardSnapshot {
    std::vector<ConnectionRow> connections;
    std::wstring statusText;
};

} // namespace netmon
