#pragma once

#include "Process/ProcessTypes.h"

#include <cstdint>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

namespace netmon {

// Thread-safe in-memory cache of the most recently observed processes,
// keyed by PID. ProcessManager owns one and uses it to diff snapshots
// between polls (to detect started/stopped processes) and to answer
// lookups without re-querying the OS every time.
class ProcessCache {
public:
    void Update(const ProcessInfo& info);
    void Remove(uint32_t pid);
    void Clear();

    std::optional<ProcessInfo> Get(uint32_t pid) const;
    std::vector<ProcessInfo> Snapshot() const;
    size_t Size() const;

private:
    mutable std::mutex mutex_;
    std::unordered_map<uint32_t, ProcessInfo> entries_;
};

} // namespace netmon
