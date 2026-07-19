#pragma once

#include "UI/ViewModel.h"

#include <Windows.h>

#include <functional>
#include <string>

namespace netmon {

// RAII wrapper around the native Win32 main window. Hosts a report-style
// ListView of active connections plus a status bar. The window is a pure
// view: it pulls data through a provider callback and never touches the
// Network/Process modules directly.
class MainWindow {
public:
    using CloseCallback = std::function<void()>;
    // Returns the current snapshot to display. Invoked on the UI thread in
    // response to an update request.
    using SnapshotProvider = std::function<DashboardSnapshot()>;

    MainWindow(HINSTANCE instance, std::wstring title);
    ~MainWindow();

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    bool Create();
    void Show(int cmdShow = SW_SHOWDEFAULT) const;
    int RunMessageLoop();

    HWND Handle() const noexcept;

    void SetOnClose(CloseCallback callback);
    void SetSnapshotProvider(SnapshotProvider provider);

    // Thread-safe: may be called from any thread to ask the UI thread to
    // pull a fresh snapshot and repaint.
    void RequestUpdate();

    // Custom message posted to trigger a data refresh on the UI thread.
    static constexpr UINT kMsgUpdate = WM_APP + 1;

private:
    static LRESULT CALLBACK WndProcStatic(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    void OnCreate(HWND hwnd);
    void OnSize();
    void RefreshFromProvider();

    HINSTANCE instance_;
    std::wstring title_;
    std::wstring className_;
    HWND hwnd_ = nullptr;
    HWND listView_ = nullptr;
    HWND statusBar_ = nullptr;
    CloseCallback onClose_;
    SnapshotProvider snapshotProvider_;
};

} // namespace netmon
