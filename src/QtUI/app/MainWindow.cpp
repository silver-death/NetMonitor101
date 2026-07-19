#include "QtUI/app/MainWindow.h"

#include "QtUI/controllers/MonitorController.h"
#include "QtUI/controllers/VirusTotalScanner.h"
#include "QtUI/models/AppTableModel.h"
#include "QtUI/util/SvgIconProvider.h"
#include "QtUI/pages/AlertsPage.h"
#include "QtUI/pages/ApplicationsPage.h"
#include "QtUI/pages/ConnectionsPage.h"
#include "QtUI/pages/DashboardPage.h"
#include "QtUI/pages/SettingsPage.h"
#include "QtUI/theme/ThemeManager.h"
#include "QtUI/widgets/GlassBackground.h"
#include "QtUI/widgets/StatusBar.h"
#include "QtUI/widgets/TitleBar.h"
#include "QtUI/widgets/TopNav.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMenu>
#include <QProcess>
#include <QSettings>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h> // GET_X_LPARAM / GET_Y_LPARAM
#include <dwmapi.h>
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif
#ifndef DWMSBT_TRANSIENTWINDOW
#define DWMSBT_TRANSIENTWINDOW 3   // Acrylic
#endif
#endif

namespace netmon::ui {

namespace {
constexpr int kResizeBorder = 6; // px hit zone for frameless resize

// Reveal a file in Explorer, selecting it. Passing "/select,<path>" through
// QProcess's argument list quotes the whole token, which Explorer can't parse
// when the path contains spaces (e.g. "C:\Program Files\..."), so it silently
// opens the default folder (Documents) instead. Using setNativeArguments lets
// us quote only the path. We also validate first and never fall back to a
// wrong folder: a real file is selected, a directory is opened, and an
// empty/unresolved path does nothing.
void revealInExplorer(const QString& path) {
    if (path.isEmpty()) return;
    const QString native = QDir::toNativeSeparators(path);
    const QFileInfo info(native);

    QProcess proc;
    proc.setProgram("explorer.exe");
    if (info.isFile()) {
        proc.setNativeArguments("/select,\"" + native + "\"");
    } else if (info.isDir()) {
        proc.setNativeArguments("\"" + native + "\"");
    } else {
        return; // path doesn't exist -- don't open the wrong place
    }
    proc.startDetached();
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    // Translucent so the Windows 11 Acrylic backdrop (enabled in
    // applyWindowChrome) shows the blurred desktop through the app.
    setAttribute(Qt::WA_TranslucentBackground, true);
    setMinimumSize(1020, 700);
    resize(1280, 900);

    auto* root = new QWidget(this);
    root->setObjectName("RootWindow");
    root->setAttribute(Qt::WA_StyledBackground, true);
    setCentralWidget(root);

    auto* outer = new QVBoxLayout(root);
    outer->setContentsMargins(1, 1, 1, 1); // room for the 1px themed border
    outer->setSpacing(0);

    titleBar_ = new TitleBar(root);
    outer->addWidget(titleBar_);

    // Top navigation rail (GlassWire-style horizontal tabs).
    topNav_ = new TopNav(root);
    outer->addWidget(topNav_);

    auto* content = new GlassBackground(root);
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);

    stack_ = new QStackedWidget(content);
    contentLayout->addWidget(stack_);
    outer->addWidget(content, 1);

    statusBar_ = new StatusBar(root);
    outer->addWidget(statusBar_);

    controller_ = new MonitorController(this);
    scanner_ = new VirusTotalScanner(this);

    // Tray icon: used for VirusTotal scan-result notifications.
    tray_ = new QSystemTrayIcon(this);
    tray_->setIcon(QIcon(SvgIconProvider::instance().pixmap(
        "logo", ThemeManager::instance().palette().accent, QSize(32, 32))));
    tray_->setToolTip("NetMonitor");

    // Right-click tray menu: without it there is no way to reopen or quit
    // once the window is hidden to the tray. Styled compact and always dark
    // (independent of the app theme) so it reads like a native tray flyout.
    auto* trayMenu = new QMenu(this);
    trayMenu->setStyleSheet(R"(
        QMenu {
            background-color: #1E232D;
            border: 1px solid rgba(255, 255, 255, 40);
            border-radius: 9px;
            padding: 4px;
            font-size: 12px;
            color: #E8EBF0;
        }
        QMenu::item {
            background: transparent;
            color: #F2F4F8;
            padding: 5px 16px 5px 10px;
            border-radius: 5px;
            margin: 1px 2px;
        }
        QMenu::item:selected {
            background-color: rgba(255, 255, 255, 26);
            color: #FFFFFF;
        }
        QMenu::separator {
            height: 1px;
            background: rgba(255, 255, 255, 30);
            margin: 4px 8px;
        }
    )");
    trayMenu->addAction("Open NetMonitor", this, [this] {
        showNormal();
        raise();
        activateWindow();
    });
    trayMenu->addSeparator();
    trayMenu->addAction("Exit", qApp, &QApplication::quit);
    tray_->setContextMenu(trayMenu);

    tray_->show();
    // Restore the window from the tray on click.
    connect(tray_, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger ||
                    reason == QSystemTrayIcon::DoubleClick) {
                    showNormal();
                    raise();
                    activateWindow();
                }
            });

    buildPages();

    // Top navigation entries (index matches stack order).
    topNav_->addTab("dashboard", "Traffic Monitor", 0);
    topNav_->addTab("applications", "Applications", 1);
    topNav_->addTab("connections", "Connections", 2);
    topNav_->addTab("alerts", "Alerts", 3);
    topNav_->addTab("settings", "Settings", 4);

    connect(topNav_, &TopNav::pageSelected, this, &MainWindow::navigateTo);
    connect(titleBar_, &TitleBar::settingsRequested, this, [this] { navigateTo(4); });

    // Live data -> dashboard.
    connect(controller_, &MonitorController::dashboardUpdated,
            dashboard_, &DashboardPage::updateData);

    // Dashboard Filter chip -> real protocol filter in the controller.
    connect(dashboard_, &DashboardPage::protocolFilterChanged,
            controller_, &MonitorController::setProtocolFilter);

    // Map table actions: reveal in Explorer / scan with VirusTotal.
    connect(dashboard_, &DashboardPage::openLocationRequested, this, &revealInExplorer);
    connect(dashboard_, &DashboardPage::scanRequested, scanner_, &VirusTotalScanner::scanFile);

    // Live stats -> status bar.
    connect(controller_, &MonitorController::statsUpdated, this,
            [this](int total, int tcp, int udp, int processes) {
                statusBar_->setState(StatusBar::State::Active, "Monitoring active");
                statusBar_->setRightText(
                    QString("Connections: %1  ·  TCP %2 · UDP %3  ·  Processes: %4")
                        .arg(total).arg(tcp).arg(udp).arg(processes));
            });

    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] {
        if (chromeApplied_) applyWindowChrome();
    });

    // Settings > Monitoring: honor the saved refresh interval.
    controller_->start(QSettings().value("monitoring/intervalMs", 2000).toInt());
}

MainWindow::~MainWindow() = default;

void MainWindow::buildPages() {
    dashboard_ = new DashboardPage(this);
    stack_->addWidget(dashboard_);                                                // 0

    // Reveal a file in Explorer (shared by all tables' folder action).
    auto reveal = [](const QString& path) { revealInExplorer(path); };

    auto* appModel = new AppTableModel(this);
    connect(controller_, &MonitorController::appsUpdated,
            appModel, &AppTableModel::setApps);
    auto* appsPage = new ApplicationsPage(appModel, scanner_, this);
    connect(appsPage, &ApplicationsPage::openLocationRequested, this, reveal);
    stack_->addWidget(appsPage);                                                  // 1

    auto* connPage = new ConnectionsPage(controller_->connectionModel(), this);
    connect(connPage, &ConnectionsPage::openLocationRequested, this, reveal);
    connect(connPage, &ConnectionsPage::scanRequested, scanner_, &VirusTotalScanner::scanFile);
    stack_->addWidget(connPage);                                                  // 2

    auto* alerts = new AlertsPage(this);
    connect(controller_, &MonitorController::alertRaised,
            alerts, &AlertsPage::addAlert);
    stack_->addWidget(alerts);                                                    // 3

    // VirusTotal verdicts: system tray notification + Alerts feed entry.
    connect(scanner_, &VirusTotalScanner::scanFinished, this,
            [this, alerts](const QString& app, const QString& verdict, bool malicious) {
                if (QSettings().value("behavior/notifications", true).toBool()) {
                    tray_->showMessage(
                        QString("VirusTotal — %1").arg(app), verdict,
                        malicious ? QSystemTrayIcon::Warning : QSystemTrayIcon::Information,
                        8000);
                }
                alerts->addAlert(QString("VirusTotal %1: %2").arg(app, verdict));
            });

    auto* settings = new SettingsPage(this);
    connect(settings, &SettingsPage::pollIntervalChanged,
            controller_, [this](int ms) { controller_->start(ms); });
    stack_->addWidget(settings);                                                  // 6
}

void MainWindow::navigateTo(int index) {
    if (index == currentIndex_ || index < 0 || index >= stack_->count()) return;
    currentIndex_ = index;
    topNav_->setCurrentIndex(index);

    // Instant swap. A QGraphicsOpacityEffect fade here forces each page
    // (tables, map) to render into an offscreen buffer, which makes the
    // switch feel heavy -- an immediate swap reads as snappier.
    stack_->setCurrentIndex(index);
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
    if (!chromeApplied_) {
        applyWindowChrome();
        chromeApplied_ = true;
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    // Settings > Behavior: hide to the tray instead of quitting.
    if (QSettings().value("behavior/minimizeToTray", false).toBool() &&
        tray_ && tray_->isVisible()) {
        hide();
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::applyWindowChrome() {
#ifdef Q_OS_WIN
    const HWND hwnd = reinterpret_cast<HWND>(winId());
    // Rounded corners.
    const DWORD pref = DWMWCP_ROUND;
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &pref, sizeof(pref));
    // Match the DWM tint/shadow to the app theme.
    const BOOL dark = ThemeManager::instance().isDarkMode() ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
    // Acrylic backdrop: the blurred desktop shows through our translucent
    // surfaces (needs WA_TranslucentBackground + Windows 11).
    const DWORD backdrop = DWMSBT_TRANSIENTWINDOW;
    DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));
#endif
}

#ifdef Q_OS_WIN
bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result) {
    if (eventType != "windows_generic_MSG") {
        return QMainWindow::nativeEvent(eventType, message, result);
    }
    auto* msg = static_cast<MSG*>(message);

    // Provide resize borders for the frameless window via hit-testing.
    if (msg->message == WM_NCHITTEST) {
        const int gx = GET_X_LPARAM(msg->lParam);
        const int gy = GET_Y_LPARAM(msg->lParam);
        const QPoint local = mapFromGlobal(QPoint(gx, gy));
        const int w = width();
        const int h = height();
        const int b = kResizeBorder;

        const bool left = local.x() < b;
        const bool right = local.x() >= w - b;
        const bool top = local.y() < b;
        const bool bottom = local.y() >= h - b;

        if (top && left)      { *result = HTTOPLEFT;     return true; }
        if (top && right)     { *result = HTTOPRIGHT;    return true; }
        if (bottom && left)   { *result = HTBOTTOMLEFT;  return true; }
        if (bottom && right)  { *result = HTBOTTOMRIGHT; return true; }
        if (left)             { *result = HTLEFT;        return true; }
        if (right)            { *result = HTRIGHT;       return true; }
        if (top)              { *result = HTTOP;         return true; }
        if (bottom)           { *result = HTBOTTOM;      return true; }
    }
    return QMainWindow::nativeEvent(eventType, message, result);
}
#endif

} // namespace netmon::ui
