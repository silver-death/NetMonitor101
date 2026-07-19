#include "Process/ProcessCache.h"

namespace netmon {

void ProcessCache::Update(const ProcessInfo& info) {
    std::scoped_lock lock(mutex_);
    entries_[info.pid] = info;
}

void ProcessCache::Remove(uint32_t pid) {
    std::scoped_lock lock(mutex_);
    entries_.erase(pid);
}

void ProcessCache::Clear() {
    std::scoped_lock lock(mutex_);
    entries_.clear();
}

std::optional<ProcessInfo> ProcessCache::Get(uint32_t pid) const {
    std::scoped_lock lock(mutex_);
    auto it = entries_.find(pid);
    if (it == entries_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<ProcessInfo> ProcessCache::Snapshot() const {
    std::scoped_lock lock(mutex_);
    std::vector<ProcessInfo> result;
    result.reserve(entries_.size());
    for (const auto& [pid, info] : entries_) {
        result.push_back(info);
    }
    return result;
}

size_t ProcessCache::Size() const {
    std::scoped_lock lock(mutex_);
    return entries_.size();
}

} // namespace netmon
