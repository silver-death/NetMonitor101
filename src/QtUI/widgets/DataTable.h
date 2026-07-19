#pragma once

#include <QTableView>

class QSortFilterProxyModel;
class QAbstractItemModel;

namespace netmon::ui {

class TableRowDelegate;

// A pre-styled QTableView wired for the app's look and common behaviors:
//   - custom rounded-row delegate with hover tracking
//   - click-to-sort headers (via a proxy model)
//   - text filtering across all columns (setFilterText)
//   - alternating rows, no visible grid, smooth scrolling
// Point it at any QAbstractItemModel with setSourceModel().
class DataTable : public QTableView {
    Q_OBJECT
public:
    explicit DataTable(QWidget* parent = nullptr);

    void setSourceModel(QAbstractItemModel* model);
    void setFilterText(const QString& text);
    // Column that filtering matches against; -1 = all columns.
    void setFilterColumn(int column);

protected:
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QSortFilterProxyModel* proxy_ = nullptr;
    TableRowDelegate* delegate_ = nullptr;
};

} // namespace netmon::ui
