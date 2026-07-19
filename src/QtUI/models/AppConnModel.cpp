#include "QtUI/models/AppConnModel.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/AppIconProvider.h"
#include "QtUI/util/CircleFlagProvider.h"
#include "QtUI/util/FlagProvider.h"
#include "QtUI/util/SvgIconProvider.h"

namespace netmon::ui {

AppConnModel::AppConnModel(QObject* parent) : QAbstractTableModel(parent) {}

void AppConnModel::setRows(const QVector<AppConnRow>& rows) {
    beginResetModel();
    rows_ = rows;
    endResetModel();
}

int AppConnModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(rows_.size());
}

int AppConnModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant AppConnModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= rows_.size()) return {};
    const AppConnRow& r = rows_[index.row()];

    if (role == PathRole) return r.iconPath;

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case ColApp:     return r.app;
            case ColCountry: return r.country;
            case ColCount:   return r.count;
        }
    }
    if (role == Qt::DecorationRole) {
        const bool haveFile = !r.iconPath.isEmpty();
        const QColor accent = ThemeManager::instance().palette().accent;
        if (index.column() == ColApp && haveFile) {
            return AppIconProvider::instance().iconForPath(r.iconPath, 18);
        }
        if (index.column() == ColCountry) {
            QPixmap flag = CircleFlagProvider::instance().flag(r.iso, 18);
            if (flag.isNull()) {
                flag = FlagProvider::instance().pixmap(
                    r.iso == "LAN" ? "local" : "internet", QSize(18, 13));
            }
            return flag;
        }
        // Action icons only when we know the executable path. The delegate
        // draws QPixmap decorations, so return pixmaps (not QIcon).
        if (index.column() == ColOpen && haveFile) {
            return SvgIconProvider::instance().pixmap("folder", accent, QSize(17, 17), 2.0);
        }
        if (index.column() == ColScan && haveFile) {
            return SvgIconProvider::instance().pixmap("search", accent, QSize(17, 17), 2.0);
        }
    }
    if (role == Qt::ToolTipRole) {
        if (index.column() == ColOpen) return "Open file location";
        if (index.column() == ColScan) return "Scan with VirusTotal";
        if (index.column() == ColApp) return r.iconPath;
    }
    return {};
}

QVariant AppConnModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColApp:     return "Application";
        case ColCountry: return "Destination";
        case ColCount:   return "Conns";
        case ColOpen:    return "";
        case ColScan:    return "";
    }
    return {};
}

} // namespace netmon::ui
