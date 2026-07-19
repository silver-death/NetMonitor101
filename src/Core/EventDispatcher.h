#pragma once

#include "Core/Event.h"

#include <cstddef>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace netmon {

// Simple synchronous publish/subscribe event bus. Modules depend on this
// instead of on each other directly, which keeps Process/Network/UI
// decoupled.
//
// Publish() dispatches on the calling thread. Handlers should be fast and
// non-blocking; long-running work belongs on a ThreadManager-owned thread
// that publishes a follow-up event when done.
class EventDispatcher {
public:
    using Handler = std::function<void(const Event&)>;
    using SubscriptionId = std::size_t;

    SubscriptionId Subscribe(EventType type, Handler handler);
    void Unsubscribe(EventType type, SubscriptionId id);
    void Publish(const Event& event) const;

private:
    struct Subscription {
        SubscriptionId id;
        Handler handler;
    };

    mutable std::mutex mutex_;
    std::unordered_map<EventType, std::vector<Subscription>> handlersByType_;
    SubscriptionId nextId_ = 1;
};

} // namespace netmon
