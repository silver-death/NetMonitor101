#include "QtUI/pages/ConnectionsPage.h"

#include "QtUI/models/ConnectionTableModel.h"
#include "QtUI/widgets/Card.h"
#include "QtUI/widgets/DataTable.h"
#include "QtUI/widgets/SearchBox.h"

#include <QHeaderView>
#include <QVBoxLayout>

namespace netmon::ui {

ConnectionsPage::ConnectionsPage(QAbstractItemModel* model, QWidget* parent)
    : Page("Connections", "Every active socket on this machine", parent) {
    auto* search = new SearchBox("Filter by process, address, state...", this);
    setHeaderWidget(search);

    // Host the table inside a card so it gets the rounded, elevated surface.
    auto* card = new Card(this);
    table_ = new DataTable(card);
    table_->setSourceModel(model);
    auto* hh = table_->horizontalHeader();
    hh->setStretchLastSection(false);
    hh->setSectionResizeMode(ConnectionTableModel::ColRemote, QHeaderView::Stretch);
    hh->setSectionResizeMode(ConnectionTableModel::ColOpen, QHeaderView::Fixed);
    hh->setSectionResizeMode(ConnectionTableModel::ColScan, QHeaderView::Fixed);
    hh->resizeSection(ConnectionTableModel::ColOpen, 46);
    hh->resizeSection(ConnectionTableModel::ColScan, 46);
    card->addBodyWidget(table_, 1);

    connect(search, &SearchBox::textChanged, table_, &DataTable::setFilterText);

    // Open-location / VirusTotal actions.
    connect(table_, &DataTable::clicked, this, [this](const QModelIndex& index) {
        const QString path = index.data(ConnectionTableModel::PathRole).toString();
        if (path.isEmpty()) return;
        if (index.column() == ConnectionTableModel::ColOpen) {
            emit openLocationRequested(path);
        } else if (index.column() == ConnectionTableModel::ColScan) {
            const QString name =
                index.siblingAtColumn(ConnectionTableModel::ColProcess).data().toString();
            emit scanRequested(name, path);
        }
    });

    contentLayout()->addWidget(card, 1);
}

} // namespace netmon::ui
