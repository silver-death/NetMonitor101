#pragma once

#include <chrono>

namespace netmon {

// The full set of event types modules can publish/subscribe to. Adding a
// new event type means adding an entry here and a matching struct in
// EventTypes.h -- nothing else in Core needs to change.
enum class EventType {
    ProcessStarted,
    ProcessStopped,
    ConnectionOpened,
    ConnectionClosed,
    SettingsChanged,
};

// Base class for all events dispatched through EventDispatcher. Concrete
// event payloads (see EventTypes.h) derive from this and add their own
// fields.
class Event {
public:
    explicit Event(EventType type)
        : type_(type), timestamp_(std::chrono::system_clock::now()) {}
    virtual ~Event() = default;

    EventType Type() const noexcept { return type_; }
    std::chrono::system_clock::time_point Timestamp() const noexcept { return timestamp_; }

private:
    EventType type_;
    std::chrono::system_clock::time_point timestamp_;
};

} // namespace netmon
