#pragma once

#include <functional>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>
#include <unordered_map>

namespace netmon {

// Owns named background worker threads. Uses std::jthread so every thread
// carries its own cooperative stop_token -- StopAll()/the destructor
// requests cancellation and joins automatically, giving graceful shutdown
// for free without manual join bookkeeping.
class ThreadManager {
public:
    using Task = std::function<void(std::stop_token)>;

    ThreadManager() = default;
    ~ThreadManager();

    ThreadManager(const ThreadManager&) = delete;
    ThreadManager& operator=(const ThreadManager&) = delete;

    // Starts a named worker. If a thread with the same name is already
    // running, it is stopped and replaced.
    void StartThread(const std::string& name, Task task);

    // Requests the named thread to stop and joins it. No-op if unknown.
    void StopThread(const std::string& name);

    // Requests all threads to stop and joins them.
    void StopAll() noexcept;

    bool IsRunning(const std::string& name) const;

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, std::jthread> threads_;
};

} // namespace netmon
