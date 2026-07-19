#pragma once

#include "Network/NetworkTypes.h"

#include <QAbstractTableModel>
#include <QVector>

namespace netmon::ui {

// Table model over the backend's ConnectionInfo list. The controller pushes
// fresh snapshots via setConnections(); the model exposes them as sortable,
// filterable rows for DataTable. Process names are supplied alongside since
// the Network layer only knows PIDs.
class ConnectionTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column {
        ColProcess = 0,
        ColPid,
        ColProtocol,
        ColLocal,
        ColRemote,
        ColState,
        ColOpen,
        ColScan,
        ColumnCount
    };
    static constexpr int PathRole = Qt::UserRole + 1;

    struct Row {
        QString process;
        quint32 pid = 0;
        QString protocol;
        QString localEndpoint;
        QString remoteEndpoint;
        QString state;
        QString path;   // exe path (for open/scan actions)
    };

    explicit ConnectionTableModel(QObject* parent = nullptr);

    void setRows(QVector<Row> rows);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    QVector<Row> rows_;
};

} // namespace netmon::ui
