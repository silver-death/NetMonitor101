#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace netmon {

struct ProcessInfo {
    uint32_t pid = 0;
    uint32_t parentPid = 0;
    std::wstring name;
    std::wstring executablePath;
    std::chrono::system_clock::time_point discoveredAt;
};

} // namespace netmon
