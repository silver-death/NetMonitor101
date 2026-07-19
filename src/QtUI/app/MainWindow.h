#pragma once

#include <QMainWindow>

class QStackedWidget;
class QSystemTrayIcon;

namespace netmon::ui {

class TitleBar;
class TopNav;
class StatusBar;
class MonitorController;
class DashboardPage;
class VirusTotalScanner;

// The application shell: a frameless window with rounded corners (Win11 DWM),
// hosting the custom title bar, a top navigation bar, a stacked page area
// with fade transitions, and the bottom status bar. Owns the
// MonitorController that feeds live data to the pages.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
#ifdef Q_OS_WIN
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
#endif

private:
    void buildPages();
    void navigateTo(int index);
    void applyWindowChrome();

    TitleBar* titleBar_ = nullptr;
    TopNav* topNav_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    StatusBar* statusBar_ = nullptr;

    MonitorController* controller_ = nullptr;
    DashboardPage* dashboard_ = nullptr;
    VirusTotalScanner* scanner_ = nullptr;
    QSystemTrayIcon* tray_ = nullptr;

    int currentIndex_ = 0;
    bool chromeApplied_ = false;
};

} // namespace netmon::ui
