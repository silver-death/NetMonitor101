#include "UI/MainWindow.h"

#include "resource.h"

#include <CommCtrl.h>

namespace netmon {

namespace {

constexpr wchar_t kClassName[] = L"NetMonitorMainWindowClass";
constexpr int kListViewId = 1000;
constexpr int kStatusBarId = 1001;

struct Column {
    const wchar_t* title;
    int width;
};

// Column layout for the connections ListView.
constexpr Column kColumns[] = {
    {L"PID", 70},
    {L"Process", 180},
    {L"Protocol", 80},
    {L"Local Address", 210},
    {L"Remote Address", 210},
    {L"State", 120},
};

void InsertRowText(HWND listView, int row, int column, const std::wstring& text) {
    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.iSubItem = column;
    item.pszText = const_cast<wchar_t*>(text.c_str());
    if (column == 0) {
        ListView_InsertItem(listView, &item);
    } else {
        ListView_SetItem(listView, &item);
    }
}

} // namespace

MainWindow::MainWindow(HINSTANCE instance, std::wstring title)
    : instance_(instance), title_(std::move(title)), className_(kClassName) {}

MainWindow::~MainWindow() {
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    UnregisterClassW(className_.c_str(), instance_);
}

bool MainWindow::Create() {
    // Common controls (ListView, status bar) must be initialized before use.
    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES;
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &MainWindow::WndProcStatic;
    wc.hInstance = instance_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszMenuName = MAKEINTRESOURCEW(IDR_MAINMENU);
    wc.lpszClassName = className_.c_str();

    if (RegisterClassExW(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    hwnd_ = CreateWindowExW(
        0,
        className_.c_str(),
        title_.c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1024, 720,
        nullptr, nullptr, instance_, this);

    return hwnd_ != nullptr;
}

void MainWindow::OnCreate(HWND hwnd) {
    statusBar_ = CreateWindowExW(
        0, STATUSCLASSNAMEW, nullptr,
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStatusBarId)), instance_, nullptr);
    SetWindowTextW(statusBar_, L"Starting...");

    listView_ = CreateWindowExW(
        0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
        0, 0, 0, 0, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kListViewId)), instance_, nullptr);

    ListView_SetExtendedListViewStyle(
        listView_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    int index = 0;
    for (const auto& column : kColumns) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.pszText = const_cast<wchar_t*>(column.title);
        col.cx = column.width;
        col.iSubItem = index;
        ListView_InsertColumn(listView_, index, &col);
        ++index;
    }
}

void MainWindow::OnSize() {
    if (statusBar_ != nullptr) {
        SendMessageW(statusBar_, WM_SIZE, 0, 0);
    }
    if (listView_ == nullptr) {
        return;
    }

    RECT client{};
    GetClientRect(hwnd_, &client);

    RECT statusRect{};
    int statusHeight = 0;
    if (statusBar_ != nullptr && GetWindowRect(statusBar_, &statusRect)) {
        statusHeight = statusRect.bottom - statusRect.top;
    }

    MoveWindow(listView_, 0, 0, client.right, client.bottom - statusHeight, TRUE);
}

void MainWindow::RefreshFromProvider() {
    if (!snapshotProvider_ || listView_ == nullptr) {
        return;
    }

    const DashboardSnapshot snapshot = snapshotProvider_();

    // Rebuild the list. Disable redraw to avoid flicker while repopulating.
    SendMessageW(listView_, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(listView_);

    int row = 0;
    for (const auto& conn : snapshot.connections) {
        InsertRowText(listView_, row, 0, conn.pid);
        InsertRowText(listView_, row, 1, conn.process);
        InsertRowText(listView_, row, 2, conn.protocol);
        InsertRowText(listView_, row, 3, conn.localEndpoint);
        InsertRowText(listView_, row, 4, conn.remoteEndpoint);
        InsertRowText(listView_, row, 5, conn.state);
        ++row;
    }

    SendMessageW(listView_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(listView_, nullptr, TRUE);

    if (statusBar_ != nullptr) {
        SetWindowTextW(statusBar_, snapshot.statusText.c_str());
    }
}

void MainWindow::Show(int cmdShow) const {
    if (hwnd_ != nullptr) {
        ShowWindow(hwnd_, cmdShow);
        UpdateWindow(hwnd_);
    }
}

int MainWindow::RunMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

HWND MainWindow::Handle() const noexcept {
    return hwnd_;
}

void MainWindow::SetOnClose(CloseCallback callback) {
    onClose_ = std::move(callback);
}

void MainWindow::SetSnapshotProvider(SnapshotProvider provider) {
    snapshotProvider_ = std::move(provider);
}

void MainWindow::RequestUpdate() {
    if (hwnd_ != nullptr) {
        PostMessageW(hwnd_, kMsgUpdate, 0, 0);
    }
}

LRESULT CALLBACK MainWindow::WndProcStatic(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = nullptr;

    if (message == WM_NCCREATE) {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self != nullptr) {
        return self->HandleMessage(hwnd, message, wParam, lParam);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            OnCreate(hwnd);
            return 0;
        case WM_SIZE:
            OnSize();
            return 0;
        case kMsgUpdate:
            RefreshFromProvider();
            return 0;
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case IDM_FILE_EXIT:
                    PostMessageW(hwnd, WM_CLOSE, 0, 0);
                    return 0;
                case IDM_VIEW_REFRESH:
                    RefreshFromProvider();
                    return 0;
                case IDM_HELP_ABOUT:
                    MessageBoxW(hwnd,
                        L"NetMonitor\n\nOpen-source network monitoring foundation.",
                        L"About NetMonitor", MB_OK | MB_ICONINFORMATION);
                    return 0;
                default:
                    break;
            }
            break;
        }
        case WM_CLOSE:
            if (onClose_) {
                onClose_();
            }
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

} // namespace netmon
