#pragma once

#include "Core/EventDispatcher.h"
#include "Logger/Logger.h"
#include "Network/NetworkManager.h"
#include "Process/ProcessManager.h"
#include "QtUI/controllers/DashboardData.h"
#include "QtUI/models/ConnectionTableModel.h"

#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVector>
#include <memory>

namespace netmon::ui {

// Bridges the C++ backend (ProcessManager + NetworkManager) to the Qt UI.
// Owns the backend managers, polls them on a QTimer, and pushes results into
// the ConnectionTableModel while emitting summary stats for the dashboard /
// status bar.
//
// Polling happens on the UI thread for simplicity; snapshots are small and
// fast to gather. If future features make collection heavier, this is the
// single place to move onto a worker thread.
class MonitorController : public QObject {
    Q_OBJECT
public:
    explicit MonitorController(QObject* parent = nullptr);

    ConnectionTableModel* connectionModel() const noexcept { return model_; }

    void start(int intervalMs = 2000);
    void stop();

    // 0 = all, 1 = TCP only, 2 = UDP only. Applies to the next poll.
    void setProtocolFilter(int mode);

signals:
    void statsUpdated(int totalConnections, int tcp, int udp, int processes);
    void dashboardUpdated(const netmon::ui::DashboardData& data);
    void appsUpdated(const QVector<netmon::ui::AppEntry>& apps);
    // Human-readable notable event, e.g. an app newly using the network.
    void alertRaised(const QString& message);

public slots:
    void pollNow();

private:
    Logger logger_;
    EventDispatcher dispatcher_;
    ProcessManager processManager_;
    NetworkManager networkManager_;

    ConnectionTableModel* model_ = nullptr;
    QTimer timer_;

    QVector<double> history_; // rolling total-connection counts for the timeline
    int protocolFilter_ = 0;  // 0 all, 1 tcp, 2 udp

    // Apps seen with network activity; used to raise "new app" alerts.
    QSet<QString> knownApps_;
    bool firstPoll_ = true;
};

} // namespace netmon::ui
