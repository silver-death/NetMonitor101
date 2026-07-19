#include "QtUI/models/ConnectionTableModel.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"

namespace netmon::ui {

ConnectionTableModel::ConnectionTableModel(QObject* parent)
    : QAbstractTableModel(parent) {}

void ConnectionTableModel::setRows(QVector<Row> rows) {
    beginResetModel();
    rows_ = std::move(rows);
    endResetModel();
}

int ConnectionTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(rows_.size());
}

int ConnectionTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant ConnectionTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= rows_.size()) return {};
    const Row& row = rows_[index.row()];

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case ColProcess:  return row.process;
            case ColPid:      return row.pid;
            case ColProtocol: return row.protocol;
            case ColLocal:    return row.localEndpoint;
            case ColRemote:   return row.remoteEndpoint;
            case ColState:    return row.state;
        }
    }

    if (role == PathRole) return row.path;

    if (role == Qt::TextAlignmentRole && index.column() == ColPid) {
        return static_cast<int>(Qt::AlignVCenter | Qt::AlignLeft);
    }

    // Action icons (only when the exe path is known).
    if (role == Qt::DecorationRole && !row.path.isEmpty()) {
        const QColor accent = ThemeManager::instance().palette().accent;
        if (index.column() == ColOpen)
            return SvgIconProvider::instance().pixmap("folder", accent, QSize(17, 17), 2.0);
        if (index.column() == ColScan)
            return SvgIconProvider::instance().pixmap("search", accent, QSize(17, 17), 2.0);
    }
    if (role == Qt::ToolTipRole) {
        if (index.column() == ColOpen) return "Open file location";
        if (index.column() == ColScan) return "Scan with VirusTotal";
    }

    // Color the state cell by semantic meaning.
    if (role == Qt::ForegroundRole && index.column() == ColState) {
        const Palette& p = ThemeManager::instance().palette();
        if (row.state == "ESTABLISHED") return p.success;
        if (row.state == "LISTEN")      return p.info;
        if (row.state.contains("WAIT")) return p.warning;
    }
    return {};
}

QVariant ConnectionTableModel::headerData(int section, Qt::Orientation orientation,
                                          int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColProcess:  return "Process";
        case ColPid:      return "PID";
        case ColProtocol: return "Protocol";
        case ColLocal:    return "Local Address";
        case ColRemote:   return "Remote Address";
        case ColState:    return "State";
        case ColOpen:     return "";
        case ColScan:     return "";
    }
    return {};
}

} // namespace netmon::ui
