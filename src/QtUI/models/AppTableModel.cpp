#include "QtUI/models/AppTableModel.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/AppIconProvider.h"
#include "QtUI/util/SvgIconProvider.h"

namespace netmon::ui {

AppTableModel::AppTableModel(QObject* parent) : QAbstractTableModel(parent) {}

void AppTableModel::setApps(const QVector<AppEntry>& apps) {
    beginResetModel();
    apps_ = apps;
    endResetModel();
}

int AppTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(apps_.size());
}

int AppTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant AppTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= apps_.size()) return {};
    const AppEntry& app = apps_[index.row()];

    if (role == PathRole) return app.path;

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case ColApp:         return app.name;
            case ColConnections: return app.connections;
            case ColTcp:         return app.tcp;
            case ColUdp:         return app.udp;
            case ColProcesses:   return app.pids;
            case ColPath:        return app.path;
        }
    }

    if (role == Qt::DecorationRole && !app.path.isEmpty()) {
        const QColor accent = ThemeManager::instance().palette().accent;
        if (index.column() == ColApp)
            return AppIconProvider::instance().iconForPath(app.path, 18);
        if (index.column() == ColOpen)
            return SvgIconProvider::instance().pixmap("folder", accent, QSize(17, 17), 2.0);
        if (index.column() == ColScan)
            return SvgIconProvider::instance().pixmap("search", accent, QSize(17, 17), 2.0);
    }
    if (role == Qt::ToolTipRole) {
        if (index.column() == ColOpen) return "Open file location";
        if (index.column() == ColScan) return "Scan with VirusTotal";
    }
    return {};
}

QVariant AppTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColApp:         return "Application";
        case ColConnections: return "Connections";
        case ColTcp:         return "TCP";
        case ColUdp:         return "UDP";
        case ColProcesses:   return "Processes";
        case ColPath:        return "Path";
        case ColOpen:        return "";
        case ColScan:        return "";
    }
    return {};
}

} // namespace netmon::ui
