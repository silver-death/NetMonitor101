#include "QtUI/widgets/DataTable.h"

#include "QtUI/widgets/TableRowDelegate.h"

#include <QHeaderView>
#include <QMouseEvent>
#include <QSortFilterProxyModel>

namespace netmon::ui {

DataTable::DataTable(QWidget* parent) : QTableView(parent) {
    proxy_ = new QSortFilterProxyModel(this);
    proxy_->setFilterCaseSensitivity(Qt::CaseInsensitive);
    proxy_->setFilterKeyColumn(-1); // match across all columns by default
    QTableView::setModel(proxy_);

    delegate_ = new TableRowDelegate(this);
    setItemDelegate(delegate_);

    setMouseTracking(true);
    setShowGrid(false);
    setAlternatingRowColors(false); // handled by the delegate
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setSortingEnabled(true);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    setFocusPolicy(Qt::NoFocus);

    verticalHeader()->setVisible(false);
    verticalHeader()->setDefaultSectionSize(38);
    horizontalHeader()->setHighlightSections(false);
    horizontalHeader()->setSectionsMovable(true);
    horizontalHeader()->setStretchLastSection(true);
    horizontalHeader()->setSortIndicatorShown(true);
    horizontalHeader()->setFixedHeight(36);
}

void DataTable::setSourceModel(QAbstractItemModel* model) {
    proxy_->setSourceModel(model);
}

void DataTable::setFilterText(const QString& text) {
    proxy_->setFilterFixedString(text);
}

void DataTable::setFilterColumn(int column) {
    proxy_->setFilterKeyColumn(column);
}

void DataTable::mouseMoveEvent(QMouseEvent* event) {
    const QModelIndex index = indexAt(event->pos());
    const int row = index.isValid() ? index.row() : -1;
    delegate_->setHoveredRow(row);
    viewport()->update();
    QTableView::mouseMoveEvent(event);
}

void DataTable::leaveEvent(QEvent* event) {
    delegate_->setHoveredRow(-1);
    viewport()->update();
    QTableView::leaveEvent(event);
}

} // namespace netmon::ui
