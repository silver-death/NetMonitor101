#include "App/Application.h"

#include "Core/EventTypes.h"
#include "Utils/FileUtils.h"
#include "Utils/StringUtils.h"

#include <algorithm>
#include <chrono>
#include <string>
#include <thread>

namespace netmon {

namespace {

constexpr char kMonitorThreadName[] = "monitor";

std::wstring FormatEndpoint(const std::wstring& address, uint16_t port) {
    if (address.empty()) {
        return L"";
    }
    // Bracket IPv6 literals so the :port is unambiguous.
    const bool isIPv6 = address.find(L':') != std::wstring::npos;
    std::wstring host = isIPv6 ? (L"[" + address + L"]") : address;
    if (port == 0) {
        return host;
    }
    return host + L":" + std::to_wstring(port);
}

LogLevel ParseLogLevel(const std::string& text) {
    if (utils::IEquals(text, "Debug")) return LogLevel::Debug;
    if (utils::IEquals(text, "Warning")) return LogLevel::Warning;
    if (utils::IEquals(text, "Error")) return LogLevel::Error;
    return LogLevel::Info;
}

// SetConsoleCtrlHandler only accepts a plain function pointer, so it can't
// capture an Application instance directly. This single pointer is the
// bridge to that OS callback; it is not used as general shared state
// anywhere else in the app.
Application* g_consoleHandlerTarget = nullptr;

BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            if (g_consoleHandlerTarget != nullptr) {
                g_consoleHandlerTarget->RequestShutdown();
            }
            return TRUE;
        default:
            return FALSE;
    }
}

} // namespace

Application::Application(HINSTANCE instance)
    : instance_(instance),
      configManager_(DataDirectory() / "config.json"),
      processManager_(logger_, eventDispatcher_),
      networkManager_(logger_, eventDispatcher_) {
    g_consoleHandlerTarget = this;
    SetConsoleCtrlHandler(&ConsoleCtrlHandler, TRUE);
}

Application::~Application() {
    SetConsoleCtrlHandler(&ConsoleCtrlHandler, FALSE);
    if (g_consoleHandlerTarget == this) {
        g_consoleHandlerTarget = nullptr;
    }
}

std::filesystem::path Application::DataDirectory() {
    return utils::GetExecutableDirectory() / "data";
}

void Application::InitializeLogger() {
    logger_.Initialize(DataDirectory() / "netmonitor.log", LogLevel::Info);
    logger_.Info("NetMonitor starting up");
}

void Application::LoadConfiguration() {
    if (!configManager_.Load()) {
        logger_.Info("No existing configuration found; writing defaults");
        configManager_.ResetToDefaults();
        configManager_.Save();
    }
    logger_.SetMinLevel(ParseLogLevel(configManager_.GetConfig().logLevel));
}

void Application::RegisterEventHandlers() {
    eventDispatcher_.Subscribe(EventType::ProcessStarted, [this](const Event& event) {
        const auto& started = static_cast<const ProcessStartedEvent&>(event);
        logger_.Debug("Process started: PID " + std::to_string(started.pid));
    });

    eventDispatcher_.Subscribe(EventType::ProcessStopped, [this](const Event& event) {
        const auto& stopped = static_cast<const ProcessStoppedEvent&>(event);
        logger_.Debug("Process stopped: PID " + std::to_string(stopped.pid));
    });

    eventDispatcher_.Subscribe(EventType::SettingsChanged, [this](const Event&) {
        logger_.Info("Settings changed; persisting configuration");
        configManager_.Save();
    });
}

bool Application::CreateMainWindow() {
    mainWindow_ = std::make_unique<MainWindow>(instance_, L"NetMonitor");
    if (!mainWindow_->Create()) {
        logger_.Error("Failed to create main window");
        return false;
    }

    // The window is about to destroy itself as part of normal WM_CLOSE
    // handling; just record that shutdown is underway so a concurrent
    // RequestShutdown() (e.g. from the console Ctrl+C handler) doesn't
    // try to post a second WM_CLOSE at it.
    mainWindow_->SetOnClose([this]() { shuttingDown_.store(true, std::memory_order_relaxed); });
    return true;
}

DashboardSnapshot Application::BuildSnapshot() {
    const auto connections = networkManager_.ConnectionMonitor().GetActiveConnections();

    DashboardSnapshot snapshot;
    snapshot.connections.reserve(connections.size());

    size_t tcpCount = 0;
    size_t udpCount = 0;

    for (const auto& conn : connections) {
        ConnectionRow row;
        row.pid = std::to_wstring(conn.pid);

        // Resolve the process name from the cache the process poll fills in.
        if (auto info = processManager_.Cache().Get(conn.pid); info && !info->name.empty()) {
            row.process = info->name;
        } else {
            row.process = (conn.pid == 0) ? L"System Idle" : L"<unknown>";
        }

        if (conn.protocol == TransportProtocol::Tcp) {
            row.protocol = L"TCP";
            ++tcpCount;
        } else {
            row.protocol = L"UDP";
            ++udpCount;
        }

        row.localEndpoint = FormatEndpoint(conn.localAddress, conn.localPort);
        row.remoteEndpoint = FormatEndpoint(conn.remoteAddress, conn.remotePort);
        row.state = conn.state;
        snapshot.connections.push_back(std::move(row));
    }

    snapshot.statusText = L"Connections: " + std::to_wstring(connections.size()) +
                          L"  (TCP " + std::to_wstring(tcpCount) +
                          L", UDP " + std::to_wstring(udpCount) + L")" +
                          L"   Processes: " + std::to_wstring(processManager_.Cache().Size());
    return snapshot;
}

void Application::PollOnce() {
    processManager_.RefreshCache();
    DashboardSnapshot snapshot = BuildSnapshot();
    {
        std::scoped_lock lock(snapshotMutex_);
        latestSnapshot_ = std::move(snapshot);
    }
    if (mainWindow_) {
        mainWindow_->RequestUpdate();
    }
}

void Application::StartMonitoring() {
    const auto interval = std::chrono::milliseconds(
        std::max<uint32_t>(250, configManager_.GetConfig().pollIntervalMs));

    threadManager_.StartThread(kMonitorThreadName, [this, interval](std::stop_token stopToken) {
        while (!stopToken.stop_requested()) {
            PollOnce();

            // Sleep in short slices so a stop request is honored promptly
            // instead of waiting out the whole poll interval.
            const auto deadline = std::chrono::steady_clock::now() + interval;
            while (!stopToken.stop_requested() &&
                   std::chrono::steady_clock::now() < deadline) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
    });

    logger_.Info("Monitoring started (poll interval " +
                 std::to_string(interval.count()) + " ms)");
}

int Application::Run() {
    InitializeLogger();
    LoadConfiguration();
    RegisterEventHandlers();

    if (!networkManager_.Initialize()) {
        logger_.Warning("NetworkManager failed to initialize");
    }

    if (!CreateMainWindow()) {
        Shutdown();
        return 1;
    }

    // The window pulls the most recent snapshot when asked to refresh.
    mainWindow_->SetSnapshotProvider([this]() {
        std::scoped_lock lock(snapshotMutex_);
        return latestSnapshot_;
    });

    mainWindow_->Show();
    StartMonitoring();

    const int exitCode = mainWindow_->RunMessageLoop();

    Shutdown();
    return exitCode;
}

void Application::RequestShutdown() noexcept {
    if (shuttingDown_.exchange(true)) {
        return;
    }
    if (mainWindow_ && mainWindow_->Handle() != nullptr) {
        PostMessageW(mainWindow_->Handle(), WM_CLOSE, 0, 0);
    } else {
        PostQuitMessage(0);
    }
}

void Application::Shutdown() {
    logger_.Info("NetMonitor shutting down");

    threadManager_.StopAll();
    networkManager_.Shutdown();
    configManager_.Save();

    logger_.Shutdown();
}

} // namespace netmon
