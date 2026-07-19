#pragma once

#include "QtUI/controllers/DashboardData.h"

#include <QAbstractTableModel>
#include <QVector>

namespace netmon::ui {

// Table model for the Applications page: one row per app with network
// activity, with its real executable icon, connection totals, and path.
class AppTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column {
        ColApp = 0,
        ColConnections,
        ColTcp,
        ColUdp,
        ColProcesses,
        ColPath,
        ColOpen,   // open file location
        ColScan,   // scan with VirusTotal
        ColumnCount
    };
    static constexpr int PathRole = Qt::UserRole + 1;

    explicit AppTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

public slots:
    void setApps(const QVector<netmon::ui::AppEntry>& apps);

private:
    QVector<AppEntry> apps_;
};

} // namespace netmon::ui
