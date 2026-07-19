#include "Core/ThreadManager.h"

namespace netmon {

ThreadManager::~ThreadManager() {
    StopAll();
}

void ThreadManager::StartThread(const std::string& name, Task task) {
    std::scoped_lock lock(mutex_);

    if (auto it = threads_.find(name); it != threads_.end()) {
        it->second.request_stop();
        if (it->second.joinable()) {
            it->second.join();
        }
        threads_.erase(it);
    }

    threads_.emplace(name, std::jthread(std::move(task)));
}

void ThreadManager::StopThread(const std::string& name) {
    std::scoped_lock lock(mutex_);
    auto it = threads_.find(name);
    if (it == threads_.end()) {
        return;
    }

    it->second.request_stop();
    if (it->second.joinable()) {
        it->second.join();
    }
    threads_.erase(it);
}

void ThreadManager::StopAll() noexcept {
    std::scoped_lock lock(mutex_);
    for (auto& [name, thread] : threads_) {
        thread.request_stop();
    }
    // jthread destructors join automatically; clearing triggers that.
    threads_.clear();
}

bool ThreadManager::IsRunning(const std::string& name) const {
    std::scoped_lock lock(mutex_);
    auto it = threads_.find(name);
    return it != threads_.end() && it->second.joinable();
}

} // namespace netmon
