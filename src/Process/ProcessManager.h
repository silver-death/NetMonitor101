#pragma once

#include "Core/EventDispatcher.h"
#include "Logger/Logger.h"
#include "Process/ProcessCache.h"
#include "Process/ProcessTypes.h"

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace netmon {

// Process enumeration / lookup skeleton. Uses only Win32 (Toolhelp32
// snapshot + QueryFullProcessImageName) -- no third-party libraries.
//
// RefreshCache() is the one piece of "real" behavior here: it enumerates
// processes and diffs against the previous snapshot to publish
// ProcessStarted/ProcessStopped events. Everything else is a minimal,
// directly-usable building block for future features (e.g. per-process
// bandwidth attribution).
class ProcessManager {
public:
    ProcessManager(Logger& logger, EventDispatcher& dispatcher);

    // Enumerates all processes currently visible to this process (subject
    // to OS access restrictions). Does not touch the cache.
    std::vector<ProcessInfo> EnumerateProcesses() const;

    // Resolves a single PID to a ProcessInfo, if it still exists.
    std::optional<ProcessInfo> GetProcessInfo(uint32_t pid) const;

    // Resolves the full executable path for a running process.
    std::optional<std::wstring> GetExecutablePath(uint32_t pid) const;

    // Enumerates processes, updates the cache, and publishes
    // ProcessStarted/ProcessStopped events for anything that changed since
    // the previous call.
    void RefreshCache();

    const ProcessCache& Cache() const noexcept;

private:
    Logger& logger_;
    EventDispatcher& dispatcher_;
    ProcessCache cache_;
    // PID -> executable path, so we don't OpenProcess every process each poll.
    mutable std::unordered_map<uint32_t, std::wstring> pathCache_;
};

} // namespace netmon
