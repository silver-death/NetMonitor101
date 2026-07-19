#include "Network/ConnectionMonitor.h"

// winsock2 must precede windows.h; ws2tcpip provides InetNtopW.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include <array>
#include <vector>

namespace netmon {

namespace {

std::wstring FormatIPv4(DWORD addr) {
    in_addr a{};
    a.S_un.S_addr = addr;
    wchar_t buffer[INET_ADDRSTRLEN] = {};
    InetNtopW(AF_INET, &a, buffer, INET_ADDRSTRLEN);
    return buffer;
}

std::wstring FormatIPv6(const UCHAR addr[16]) {
    in6_addr a{};
    std::memcpy(&a, addr, 16);
    wchar_t buffer[INET6_ADDRSTRLEN] = {};
    InetNtopW(AF_INET6, &a, buffer, INET6_ADDRSTRLEN);
    return buffer;
}

// Table ports are stored in network byte order in the low 16 bits.
uint16_t PortFromTable(DWORD port) {
    return ntohs(static_cast<u_short>(port & 0xFFFF));
}

std::wstring TcpStateToString(DWORD state) {
    switch (state) {
        case MIB_TCP_STATE_CLOSED:     return L"CLOSED";
        case MIB_TCP_STATE_LISTEN:     return L"LISTEN";
        case MIB_TCP_STATE_SYN_SENT:   return L"SYN_SENT";
        case MIB_TCP_STATE_SYN_RCVD:   return L"SYN_RCVD";
        case MIB_TCP_STATE_ESTAB:      return L"ESTABLISHED";
        case MIB_TCP_STATE_FIN_WAIT1:  return L"FIN_WAIT1";
        case MIB_TCP_STATE_FIN_WAIT2:  return L"FIN_WAIT2";
        case MIB_TCP_STATE_CLOSE_WAIT: return L"CLOSE_WAIT";
        case MIB_TCP_STATE_CLOSING:    return L"CLOSING";
        case MIB_TCP_STATE_LAST_ACK:   return L"LAST_ACK";
        case MIB_TCP_STATE_TIME_WAIT:  return L"TIME_WAIT";
        case MIB_TCP_STATE_DELETE_TCB: return L"DELETE_TCB";
        default:                       return L"UNKNOWN";
    }
}

} // namespace

bool ConnectionMonitor::Start() {
    running_ = true;
    logger_.Info("ConnectionMonitor started (IP Helper API)");
    return true;
}

void ConnectionMonitor::Stop() {
    running_ = false;
}

bool ConnectionMonitor::IsRunning() const {
    return running_;
}

void ConnectionMonitor::CollectTcp(std::vector<ConnectionInfo>& out, bool ipv6) const {
    const ULONG family = ipv6 ? AF_INET6 : AF_INET;
    ULONG size = 0;

    // First call sizes the buffer, second call fills it.
    GetExtendedTcpTable(nullptr, &size, FALSE, family, TCP_TABLE_OWNER_PID_ALL, 0);
    if (size == 0) {
        return;
    }

    std::vector<std::byte> buffer(size);
    if (GetExtendedTcpTable(buffer.data(), &size, FALSE, family,
                            TCP_TABLE_OWNER_PID_ALL, 0) != NO_ERROR) {
        logger_.Warning("ConnectionMonitor: GetExtendedTcpTable failed");
        return;
    }

    if (!ipv6) {
        const auto* table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID*>(buffer.data());
        for (DWORD i = 0; i < table->dwNumEntries; ++i) {
            const auto& row = table->table[i];
            ConnectionInfo info;
            info.protocol = TransportProtocol::Tcp;
            info.pid = row.dwOwningPid;
            info.localAddress = FormatIPv4(row.dwLocalAddr);
            info.localPort = PortFromTable(row.dwLocalPort);
            info.remoteAddress = FormatIPv4(row.dwRemoteAddr);
            info.remotePort = PortFromTable(row.dwRemotePort);
            info.state = TcpStateToString(row.dwState);
            out.push_back(std::move(info));
        }
    } else {
        const auto* table = reinterpret_cast<const MIB_TCP6TABLE_OWNER_PID*>(buffer.data());
        for (DWORD i = 0; i < table->dwNumEntries; ++i) {
            const auto& row = table->table[i];
            ConnectionInfo info;
            info.protocol = TransportProtocol::Tcp;
            info.pid = row.dwOwningPid;
            info.localAddress = FormatIPv6(row.ucLocalAddr);
            info.localPort = PortFromTable(row.dwLocalPort);
            info.remoteAddress = FormatIPv6(row.ucRemoteAddr);
            info.remotePort = PortFromTable(row.dwRemotePort);
            info.state = TcpStateToString(row.dwState);
            out.push_back(std::move(info));
        }
    }
}

void ConnectionMonitor::CollectUdp(std::vector<ConnectionInfo>& out, bool ipv6) const {
    const ULONG family = ipv6 ? AF_INET6 : AF_INET;
    ULONG size = 0;

    GetExtendedUdpTable(nullptr, &size, FALSE, family, UDP_TABLE_OWNER_PID, 0);
    if (size == 0) {
        return;
    }

    std::vector<std::byte> buffer(size);
    if (GetExtendedUdpTable(buffer.data(), &size, FALSE, family,
                            UDP_TABLE_OWNER_PID, 0) != NO_ERROR) {
        logger_.Warning("ConnectionMonitor: GetExtendedUdpTable failed");
        return;
    }

    if (!ipv6) {
        const auto* table = reinterpret_cast<const MIB_UDPTABLE_OWNER_PID*>(buffer.data());
        for (DWORD i = 0; i < table->dwNumEntries; ++i) {
            const auto& row = table->table[i];
            ConnectionInfo info;
            info.protocol = TransportProtocol::Udp;
            info.pid = row.dwOwningPid;
            info.localAddress = FormatIPv4(row.dwLocalAddr);
            info.localPort = PortFromTable(row.dwLocalPort);
            // UDP is connectionless: no remote endpoint / state.
            out.push_back(std::move(info));
        }
    } else {
        const auto* table = reinterpret_cast<const MIB_UDP6TABLE_OWNER_PID*>(buffer.data());
        for (DWORD i = 0; i < table->dwNumEntries; ++i) {
            const auto& row = table->table[i];
            ConnectionInfo info;
            info.protocol = TransportProtocol::Udp;
            info.pid = row.dwOwningPid;
            info.localAddress = FormatIPv6(row.ucLocalAddr);
            info.localPort = PortFromTable(row.dwLocalPort);
            out.push_back(std::move(info));
        }
    }
}

std::vector<ConnectionInfo> ConnectionMonitor::GetActiveConnections() const {
    std::vector<ConnectionInfo> result;
    CollectTcp(result, /*ipv6=*/false);
    CollectTcp(result, /*ipv6=*/true);
    CollectUdp(result, /*ipv6=*/false);
    CollectUdp(result, /*ipv6=*/true);
    return result;
}

} // namespace netmon
