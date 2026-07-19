#pragma once

#include "QtUI/controllers/DashboardData.h"

#include <QAbstractTableModel>
#include <QVector>

namespace netmon::ui {

// Table model for the map view's left panel: one row per (app, destination
// country), with the app's real icon and the destination's circular flag.
class AppConnModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column { ColApp = 0, ColCountry, ColCount, ColOpen, ColScan, ColumnCount };
    static constexpr int PathRole = Qt::UserRole + 1;

    explicit AppConnModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

public slots:
    void setRows(const QVector<netmon::ui::AppConnRow>& rows);

private:
    QVector<AppConnRow> rows_;
};

} // namespace netmon::ui
