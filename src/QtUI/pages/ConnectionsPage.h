#pragma once

#include "QtUI/pages/Page.h"

class QAbstractItemModel;

namespace netmon::ui {

class DataTable;

// Full-width live table of active network connections, backed by the
// ConnectionTableModel. Includes a search box that filters rows as you type.
class ConnectionsPage : public Page {
    Q_OBJECT
public:
    ConnectionsPage(QAbstractItemModel* model, QWidget* parent = nullptr);

signals:
    void openLocationRequested(const QString& path);
    void scanRequested(const QString& app, const QString& path);

private:
    DataTable* table_ = nullptr;
};

} // namespace netmon::ui
