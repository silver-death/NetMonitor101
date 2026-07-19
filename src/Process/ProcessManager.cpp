#include "Process/ProcessManager.h"

#include "Core/EventTypes.h"

#include <Windows.h>
#include <TlHelp32.h>

#include <algorithm>
#include <unordered_set>

namespace netmon {

ProcessManager::ProcessManager(Logger& logger, EventDispatcher& dispatcher)
    : logger_(logger), dispatcher_(dispatcher) {}

std::vector<ProcessInfo> ProcessManager::EnumerateProcesses() const {
    std::vector<ProcessInfo> result;

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        logger_.Warning("ProcessManager: failed to create process snapshot");
        return result;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snapshot, &entry)) {
        const auto now = std::chrono::system_clock::now();
        std::unordered_set<uint32_t> livePids;
        do {
            ProcessInfo info;
            info.pid = entry.th32ProcessID;
            info.parentPid = entry.th32ParentProcessID;
            info.name = entry.szExeFile;
            info.discoveredAt = now;

            // An executable path never changes for a PID's lifetime, and
            // querying it means an OpenProcess per process -- far too costly
            // to repeat for every process on every poll. Cache by PID.
            livePids.insert(info.pid);
            if (auto it = pathCache_.find(info.pid); it != pathCache_.end()) {
                info.executablePath = it->second;
            } else {
                info.executablePath = GetExecutablePath(info.pid).value_or(std::wstring{});
                pathCache_.emplace(info.pid, info.executablePath);
            }
            result.push_back(std::move(info));
        } while (Process32NextW(snapshot, &entry));

        // Drop cache entries for processes that have exited.
        for (auto it = pathCache_.begin(); it != pathCache_.end();) {
            it = livePids.count(it->first) ? std::next(it) : pathCache_.erase(it);
        }
    }

    CloseHandle(snapshot);
    return result;
}

std::optional<ProcessInfo> ProcessManager::GetProcessInfo(uint32_t pid) const {
    for (auto& info : EnumerateProcesses()) {
        if (info.pid == pid) {
            return info;
        }
    }
    return std::nullopt;
}

std::optional<std::wstring> ProcessManager::GetExecutablePath(uint32_t pid) const {
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (process == nullptr) {
        return std::nullopt;
    }

    wchar_t buffer[MAX_PATH];
    DWORD size = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(process, 0, buffer, &size);
    CloseHandle(process);

    if (!ok) {
        return std::nullopt;
    }
    return std::wstring(buffer, size);
}

void ProcessManager::RefreshCache() {
    const auto current = EnumerateProcesses();

    std::unordered_set<uint32_t> currentPids;
    currentPids.reserve(current.size());

    for (const auto& info : current) {
        currentPids.insert(info.pid);
        const bool isNew = !cache_.Get(info.pid).has_value();
        cache_.Update(info);
        if (isNew) {
            dispatcher_.Publish(ProcessStartedEvent(info.pid, info.name, info.executablePath));
        }
    }

    for (const auto& previous : cache_.Snapshot()) {
        if (!currentPids.contains(previous.pid)) {
            cache_.Remove(previous.pid);
            dispatcher_.Publish(ProcessStoppedEvent(previous.pid, previous.name));
        }
    }
}

const ProcessCache& ProcessManager::Cache() const noexcept {
    return cache_;
}

} // namespace netmon
