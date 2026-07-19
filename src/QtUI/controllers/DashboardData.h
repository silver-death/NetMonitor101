#pragma once

#include <QString>
#include <QVector>

namespace netmon::ui {

// One ranked entry in a dashboard column (e.g. an app, a host, a service).
struct AggRow {
    QString label;
    qint64 value = 0;     // magnitude used for the bar + display
    int colorIndex = 0;   // index into ThemeManager::categoryColor
    QString iconPath;     // exe path -> real app icon (Apps column); else empty
    QString flagCode;     // flag asset name -> country/local (Countries column)
};

// One application aggregated across its network connections (Applications
// page table row).
struct AppEntry {
    QString name;
    QString path;
    int connections = 0;
    int tcp = 0;
    int udp = 0;
    int pids = 0;
};

// One row of the map's left-hand table: an app and a destination country it
// is connecting to, with how many sockets.
struct AppConnRow {
    QString app;
    QString iconPath;  // exe path -> real icon
    QString iso;       // country ISO (or "LAN")
    QString country;
    int count = 0;
};

// A geolocated endpoint the world map plots (aggregated per country).
struct GeoEndpoint {
    double lat = 0.0;
    double lng = 0.0;
    QString iso;
    QString country;
    int count = 0;
    bool flagged = false;
};

// A full snapshot the TrafficMonitor dashboard renders in one pass. Produced
// by MonitorController from live connection data.
struct DashboardData {
    QVector<AggRow> apps;      // by process
    QVector<AggRow> hosts;     // by remote address
    QVector<AggRow> services;  // by well-known port -> service name
    QVector<AggRow> states;    // by TCP state / UDP

    int total = 0;
    int tcp = 0;
    int udp = 0;
    int processes = 0;

    int wan = 0;   // connections to public addresses
    int lan = 0;   // connections to private/loopback addresses

    QVector<double> history; // rolling total-connection count for the timeline

    QVector<GeoEndpoint> geo;        // geolocated remote endpoints for the world map
    QVector<AppConnRow> appConns;    // app -> destination-country table (map view)
};

} // namespace netmon::ui
