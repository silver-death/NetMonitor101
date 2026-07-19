#include "Network/AdapterEnumerator.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include <vector>

namespace netmon {

std::vector<AdapterInfo> EnumerateAdapters() {
    std::vector<AdapterInfo> result;

    ULONG size = 0;
    const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, nullptr, &size);
    if (size == 0) {
        return result;
    }

    std::vector<std::byte> buffer(size);
    auto* addresses = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data());
    if (GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, addresses, &size) != NO_ERROR) {
        return result;
    }

    for (auto* adapter = addresses; adapter != nullptr; adapter = adapter->Next) {
        AdapterInfo info;
        info.name = adapter->FriendlyName ? adapter->FriendlyName : L"";
        info.description = adapter->Description ? adapter->Description : L"";
        info.isUp = adapter->OperStatus == IfOperStatusUp;
        info.isLoopback = adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK;
        info.isWireless = adapter->IfType == IF_TYPE_IEEE80211;
        info.transmitSpeedBps = adapter->TransmitLinkSpeed;
        info.receiveSpeedBps = adapter->ReceiveLinkSpeed;

        for (auto* ua = adapter->FirstUnicastAddress; ua != nullptr; ua = ua->Next) {
            wchar_t text[INET6_ADDRSTRLEN] = {};
            const auto* sa = ua->Address.lpSockaddr;
            if (sa->sa_family == AF_INET) {
                const auto* v4 = reinterpret_cast<const sockaddr_in*>(sa);
                InetNtopW(AF_INET, &v4->sin_addr, text, INET6_ADDRSTRLEN);
                info.ipv4Addresses.emplace_back(text);
            } else if (sa->sa_family == AF_INET6) {
                const auto* v6 = reinterpret_cast<const sockaddr_in6*>(sa);
                InetNtopW(AF_INET6, &v6->sin6_addr, text, INET6_ADDRSTRLEN);
                info.ipv6Addresses.emplace_back(text);
            }
        }

        result.push_back(std::move(info));
    }
    return result;
}

} // namespace netmon
