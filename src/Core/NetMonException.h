#pragma once

#include <stdexcept>
#include <string>

namespace netmon {

// Base exception type for application-level errors (as opposed to
// std::* exceptions raised by the standard library itself). Catching
// NetMonException at the top of main() distinguishes "expected" failure
// modes (bad config, missing privileges, etc.) from programming errors.
class NetMonException : public std::runtime_error {
public:
    explicit NetMonException(const std::string& message) : std::runtime_error(message) {}
};

} // namespace netmon
