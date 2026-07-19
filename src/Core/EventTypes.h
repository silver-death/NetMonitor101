#pragma once

// Concrete event payloads published through EventDispatcher. These are
// infrastructure only for now -- Process/Network modules publish a subset
// of them minimally (see ProcessManager), the rest exist so future feature
// work has a stable contract to plug into without touching Core.

#include "Core/Event.h"

#include <cstdint>
#include <string>

namespace netmon {

class ProcessStartedEvent : public Event {
public:
    ProcessStartedEvent(uint32_t pid, std::wstring processName, std::wstring executablePath)
        : Event(EventType::ProcessStarted),
          pid(pid),
          processName(std::move(processName)),
          executablePath(std::move(executablePath)) {}

    uint32_t pid;
    std::wstring processName;
    std::wstring executablePath;
};

class ProcessStoppedEvent : public Event {
public:
    ProcessStoppedEvent(uint32_t pid, std::wstring processName)
        : Event(EventType::ProcessStopped), pid(pid), processName(std::move(processName)) {}

    uint32_t pid;
    std::wstring processName;
};

class ConnectionOpenedEvent : public Event {
public:
    ConnectionOpenedEvent(uint32_t pid, std::wstring remoteAddress, uint16_t remotePort)
        : Event(EventType::ConnectionOpened),
          pid(pid),
          remoteAddress(std::move(remoteAddress)),
          remotePort(remotePort) {}

    uint32_t pid;
    std::wstring remoteAddress;
    uint16_t remotePort;
};

class ConnectionClosedEvent : public Event {
public:
    ConnectionClosedEvent(uint32_t pid, std::wstring remoteAddress, uint16_t remotePort)
        : Event(EventType::ConnectionClosed),
          pid(pid),
          remoteAddress(std::move(remoteAddress)),
          remotePort(remotePort) {}

    uint32_t pid;
    std::wstring remoteAddress;
    uint16_t remotePort;
};

class SettingsChangedEvent : public Event {
public:
    explicit SettingsChangedEvent(std::string settingKey)
        : Event(EventType::SettingsChanged), settingKey(std::move(settingKey)) {}

    std::string settingKey;
};

} // namespace netmon
