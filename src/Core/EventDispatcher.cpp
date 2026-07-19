#include "Core/EventDispatcher.h"

#include <algorithm>

namespace netmon {

EventDispatcher::SubscriptionId EventDispatcher::Subscribe(EventType type, Handler handler) {
    std::scoped_lock lock(mutex_);
    const SubscriptionId id = nextId_++;
    handlersByType_[type].push_back(Subscription{id, std::move(handler)});
    return id;
}

void EventDispatcher::Unsubscribe(EventType type, SubscriptionId id) {
    std::scoped_lock lock(mutex_);
    auto it = handlersByType_.find(type);
    if (it == handlersByType_.end()) {
        return;
    }

    auto& subscriptions = it->second;
    subscriptions.erase(
        std::remove_if(subscriptions.begin(), subscriptions.end(),
            [id](const Subscription& sub) { return sub.id == id; }),
        subscriptions.end());
}

void EventDispatcher::Publish(const Event& event) const {
    // Copy the handler list under the lock, then invoke outside it so a
    // handler that subscribes/unsubscribes doesn't deadlock.
    std::vector<Handler> handlersToInvoke;
    {
        std::scoped_lock lock(mutex_);
        auto it = handlersByType_.find(event.Type());
        if (it == handlersByType_.end()) {
            return;
        }
        handlersToInvoke.reserve(it->second.size());
        for (const auto& subscription : it->second) {
            handlersToInvoke.push_back(subscription.handler);
        }
    }

    for (const auto& handler : handlersToInvoke) {
        handler(event);
    }
}

} // namespace netmon
