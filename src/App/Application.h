#pragma once

#include "Core/ConfigManager.h"
#include "Core/EventDispatcher.h"
#include "Core/ThreadManager.h"
#include "Logger/Logger.h"
#include "Network/NetworkManager.h"
#include "Process/ProcessManager.h"
#include "UI/MainWindow.h"
#include "UI/ViewModel.h"

#include <Windows.h>

#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>

namespace netmon {

// Top-level orchestrator. Owns every module and wires them together
// (constructor injection -- no globals). This is intentionally the only
// class that knows about all of Core, Process, Network, and UI at once;
// the modules themselves stay decoupled from each other.
class Application {
public:
    explicit Application(HINSTANCE instance);
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    // Initializes all modules, shows the main window, runs the message
    // loop, and shuts down cleanly. Returns the process exit code.
    int Run();

    // Requests shutdown from any thread (window close, console Ctrl+C,
    // fatal error). Safe to call more than once.
    void RequestShutdown() noexcept;

private:
    static std::filesystem::path DataDirectory();

    void InitializeLogger();
    void LoadConfiguration();
    void RegisterEventHandlers();
    bool CreateMainWindow();
    void StartMonitoring();
    void PollOnce();
    DashboardSnapshot BuildSnapshot();
    void Shutdown();

    HINSTANCE instance_;
    std::atomic<bool> shuttingDown_{false};

    Logger logger_;
    ConfigManager configManager_;
    EventDispatcher eventDispatcher_;
    ThreadManager threadManager_;
    ProcessManager processManager_;
    NetworkManager networkManager_;
    std::unique_ptr<MainWindow> mainWindow_;

    // Latest snapshot produced by the monitor thread and consumed by the
    // UI thread. Guarded because the two run concurrently.
    mutable std::mutex snapshotMutex_;
    DashboardSnapshot latestSnapshot_;
};

} // namespace netmon
