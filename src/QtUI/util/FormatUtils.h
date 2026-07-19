#pragma once

#include <QString>
#include <cstdint>
#include <string>

namespace netmon::ui {

// Builds a "host:port" (or bracketed "[v6]:port") display string from the
// backend's wide-string address and numeric port. Empty address -> empty.
inline QString formatEndpoint(const std::wstring& address, std::uint16_t port) {
    if (address.empty()) return {};
    QString host = QString::fromStdWString(address);
    if (host.contains(':')) host = "[" + host + "]"; // IPv6 literal
    if (port == 0) return host;
    return host + ":" + QString::number(port);
}

} // namespace netmon::ui
