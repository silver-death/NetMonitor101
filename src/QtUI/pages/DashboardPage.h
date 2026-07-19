#pragma once

#include "QtUI/controllers/DashboardData.h"
#include "QtUI/pages/Page.h"

class QLabel;
class QPushButton;
class QStackedWidget;

namespace netmon::ui {

class StatColumn;
class GaugeWidget;
class MeterBar;
class GraphWidget;
class WorldMapWidget;
class AppConnModel;

// The Traffic Monitor dashboard: a dense, GlassWire-style layout with a
// view toggle (columns / graph / globe), four ranked data columns, a summary
// strip (total gauge + WAN/LAN meters), and a live area-chart timeline.
// All values come from live connection data via updateData().
class DashboardPage : public Page {
    Q_OBJECT
public:
    explicit DashboardPage(QWidget* parent = nullptr);

signals:
    // 0 = all, 1 = TCP only, 2 = UDP only.
    void protocolFilterChanged(int mode);
    void openLocationRequested(const QString& path);
    void scanRequested(const QString& app, const QString& path);

public slots:
    void updateData(const DashboardData& data);

private:
    void buildFilterMenu(QPushButton* chip);
    void buildRangeMenu(QPushButton* chip);

    QWidget* buildColumnsView();
    QWidget* buildGraphView();
    QWidget* buildGlobeView();
    QWidget* buildSummaryStrip();
    QWidget* buildTimeline();

    QStackedWidget* viewStack_ = nullptr;

    StatColumn* appsColumn_ = nullptr;
    StatColumn* hostsColumn_ = nullptr;
    StatColumn* servicesColumn_ = nullptr;
    StatColumn* statesColumn_ = nullptr;

    GaugeWidget* gauge_ = nullptr;
    MeterBar* wanMeter_ = nullptr;
    MeterBar* lanMeter_ = nullptr;
    QLabel* tcpLabel_ = nullptr;
    QLabel* udpLabel_ = nullptr;

    WorldMapWidget* map_ = nullptr;
    AppConnModel* appConnModel_ = nullptr;
    GraphWidget* bigGraph_ = nullptr;
    GraphWidget* timeline_ = nullptr;
    int bigGraphSeries_ = -1;
    int timelineSeries_ = -1;

    qint64 gaugeScale_ = 50; // adaptive gauge maximum
};

} // namespace netmon::ui
