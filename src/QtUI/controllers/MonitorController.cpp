#include "QtUI/controllers/MonitorController.h"

#include "QtUI/util/FormatUtils.h"
#include "QtUI/util/GeoIp.h"

#include <QHash>
#include <QString>

#include <algorithm>

namespace netmon::ui {

namespace {

// Maps a well-known port to a friendly service name for the Traffic Type
// column. Falls back to "Port N" for anything unrecognized.
QString serviceForPort(quint16 port) {
    switch (port) {
        case 443:   return "HTTPS";
        case 80:    return "HTTP";
        case 53:    return "DNS";
        case 22:    return "SSH";
        case 3389:  return "RDP";
        case 123:   return "NTP";
        case 25:
        case 465:
        case 587:   return "Email";
        case 993:   return "IMAPS";
        case 445:   return "SMB";
        case 5353:  return "mDNS";
        case 1900:  return "SSDP";
        case 0:     return "Listening";
        default:    return QString("Port %1").arg(port);
    }
}

// Private / loopback / link-local => LAN; everything else => WAN.
// Turns a count map into a color-ranked, descending, top-N row list.
QVector<AggRow> topRows(const QHash<QString, qint64>& counts, int limit) {
    QVector<AggRow> rows;
    rows.reserve(counts.size());
    for (auto it = counts.constBegin(); it != counts.constEnd(); ++it) {
        rows.push_back(AggRow{it.key(), it.value(), 0});
    }
    std::sort(rows.begin(), rows.end(),
              [](const AggRow& a, const AggRow& b) { return a.value > b.value; });
    if (rows.size() > limit) rows.resize(limit);
    for (int i = 0; i < rows.size(); ++i) rows[i].colorIndex = i;
    return rows;
}

} // namespace

MonitorController::MonitorController(QObject* parent)
    : QObject(parent),
      processManager_(logger_, dispatcher_),
      networkManager_(logger_, dispatcher_) {
    model_ = new ConnectionTableModel(this);
    networkManager_.Initialize();
    connect(&timer_, &QTimer::timeout, this, &MonitorController::pollNow);
}

void MonitorController::start(int intervalMs) {
    pollNow();
    timer_.start(intervalMs);
}

void MonitorController::stop() {
    timer_.stop();
}

void MonitorController::setProtocolFilter(int mode) {
    protocolFilter_ = mode;
    pollNow(); // apply immediately rather than waiting for the next tick
}

void MonitorController::pollNow() {
    processManager_.RefreshCache();
    const auto connections = networkManager_.ConnectionMonitor().GetActiveConnections();

    QVector<ConnectionTableModel::Row> rows;
    rows.reserve(static_cast<int>(connections.size()));

    QHash<QString, qint64> appCounts, hostCounts, serviceCounts, countryCounts;
    QHash<QString, QString> appPaths;        // process name -> representative exe path
    QHash<QString, QString> countryIso;      // country name -> ISO
    QHash<QString, AppEntry> appAgg;         // Applications page rows
    QHash<QString, QSet<quint32>> appPids;   // process name -> distinct PIDs
    QHash<QString, GeoEndpoint> geoAgg;      // ISO -> world-map endpoint
    QHash<QString, AppConnRow> appConnAgg;   // "app|iso" -> map-table row
    int tcp = 0, udp = 0, wan = 0, lan = 0;

    const GeoIp& geoip = GeoIp::instance();

    for (const auto& c : connections) {
        // Protocol filter (from the dashboard Filter chip).
        const bool connIsTcp = c.protocol == TransportProtocol::Tcp;
        if ((protocolFilter_ == 1 && !connIsTcp) || (protocolFilter_ == 2 && connIsTcp)) {
            continue;
        }

        // --- table row (Connections page) ---
        ConnectionTableModel::Row row;
        row.pid = c.pid;
        QString processName;
        QString processPath;
        if (auto info = processManager_.Cache().Get(c.pid); info && !info->name.empty()) {
            processName = QString::fromStdWString(info->name);
            processPath = QString::fromStdWString(info->executablePath);
        } else {
            processName = (c.pid == 0) ? "System" : "<unknown>";
        }
        row.process = processName;

        const bool isTcp = c.protocol == TransportProtocol::Tcp;
        row.protocol = isTcp ? "TCP" : "UDP";
        isTcp ? ++tcp : ++udp;
        row.localEndpoint = formatEndpoint(c.localAddress, c.localPort);
        row.remoteEndpoint = formatEndpoint(c.remoteAddress, c.remotePort);
        row.state = QString::fromStdWString(c.state);
        row.path = processPath;
        rows.push_back(row);

        // --- aggregations (dashboard) ---
        ++appCounts[processName];
        if (!processPath.isEmpty() && !appPaths.contains(processName)) {
            appPaths.insert(processName, processPath);
        }

        // --- aggregations (Applications page) ---
        AppEntry& app = appAgg[processName];
        app.name = processName;
        if (app.path.isEmpty()) app.path = processPath;
        ++app.connections;
        connIsTcp ? ++app.tcp : ++app.udp;
        appPids[processName].insert(c.pid);

        const QString remote = QString::fromStdWString(c.remoteAddress);
        if (!remote.isEmpty() && remote != "0.0.0.0" && remote != "::") {
            ++hostCounts[remote];
        }

        const quint16 svcPort = c.remotePort != 0 ? c.remotePort : c.localPort;
        ++serviceCounts[serviceForPort(svcPort)];

        // Geolocation via the offline resolver.
        if (auto loc = geoip.resolve(remote)) {
            const QString iso = loc->isLocal ? "LAN" : loc->iso;
            // Per-app destination table row.
            AppConnRow& acr = appConnAgg[processName + "|" + iso];
            acr.app = processName; acr.iso = iso; acr.country = loc->country;
            if (acr.iconPath.isEmpty()) acr.iconPath = processPath;
            ++acr.count;

            if (loc->isLocal) {
                ++lan;
                ++countryCounts[QString("Local Network")];
                countryIso.insert("Local Network", "LAN");
            } else {
                ++wan;
                ++countryCounts[loc->country];
                countryIso.insert(loc->country, loc->iso);
                GeoEndpoint& ep = geoAgg[loc->iso];
                ep.iso = loc->iso; ep.country = loc->country;
                ep.lat = loc->lat; ep.lng = loc->lng;
                ++ep.count;
            }
        } else if (!remote.isEmpty()) {
            // Public but unplaceable (e.g. IPv6 without a full DB).
            ++wan;
            ++countryCounts[QString("Unknown")];
            countryIso.insert("Unknown", "");
        }
    }

    const int total = static_cast<int>(rows.size()); // after protocol filter
    model_->setRows(std::move(rows));
    const int processes = static_cast<int>(processManager_.Cache().Size());

    history_.push_back(static_cast<double>(total));
    while (history_.size() > 120) history_.removeFirst();

    DashboardData data;
    data.apps = topRows(appCounts, 8);
    data.hosts = topRows(hostCounts, 8);
    data.services = topRows(serviceCounts, 8);
    data.states = topRows(countryCounts, 8);

    // Attach real app icons (by exe path) to the Apps rows.
    for (auto& r : data.apps) {
        r.iconPath = appPaths.value(r.label);
    }
    // Flag code = ISO for real countries (circle flags cover them),
    // "local" for the LAN, "internet" for anything unplaceable.
    for (auto& r : data.states) {
        if (r.label == "Local Network") { r.flagCode = "lan"; continue; }
        if (r.label == "Unknown")       { r.flagCode = "internet"; continue; }
        r.flagCode = countryIso.value(r.label).toLower();
    }

    // World-map endpoints.
    data.geo.clear();
    data.geo.reserve(geoAgg.size());
    for (auto it = geoAgg.begin(); it != geoAgg.end(); ++it) {
        data.geo.push_back(it.value());
    }

    // Map-view table rows (app -> destination country), ranked by count.
    data.appConns.clear();
    data.appConns.reserve(appConnAgg.size());
    for (auto it = appConnAgg.begin(); it != appConnAgg.end(); ++it) {
        data.appConns.push_back(it.value());
    }
    std::sort(data.appConns.begin(), data.appConns.end(),
              [](const AppConnRow& a, const AppConnRow& b) { return a.count > b.count; });

    data.total = total;
    data.tcp = tcp;
    data.udp = udp;
    data.processes = processes;
    data.wan = wan;
    data.lan = lan;
    data.history = history_;

    emit statsUpdated(total, tcp, udp, processes);
    emit dashboardUpdated(data);

    // --- Applications page rows, ranked by connection count ---
    QVector<AppEntry> apps;
    apps.reserve(appAgg.size());
    for (auto it = appAgg.begin(); it != appAgg.end(); ++it) {
        it.value().pids = static_cast<int>(appPids.value(it.key()).size());
        apps.push_back(it.value());
    }
    std::sort(apps.begin(), apps.end(),
              [](const AppEntry& a, const AppEntry& b) { return a.connections > b.connections; });
    emit appsUpdated(apps);

    // --- "new app on the network" alerts (skip the initial snapshot) ---
    for (const auto& app : apps) {
        if (!knownApps_.contains(app.name)) {
            knownApps_.insert(app.name);
            if (!firstPoll_) {
                emit alertRaised(QString("New app using the network: %1").arg(app.name));
            }
        }
    }
    firstPoll_ = false;
}

} // namespace netmon::ui
