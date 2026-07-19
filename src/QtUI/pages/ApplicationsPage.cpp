#include "QtUI/pages/ApplicationsPage.h"

#include "QtUI/controllers/VirusTotalScanner.h"
#include "QtUI/models/AppTableModel.h"
#include "QtUI/widgets/Card.h"
#include "QtUI/widgets/DataTable.h"
#include "QtUI/widgets/SearchBox.h"

#include <QHeaderView>
#include <QVBoxLayout>

namespace netmon::ui {

ApplicationsPage::ApplicationsPage(QAbstractItemModel* model, VirusTotalScanner* scanner,
                                   QWidget* parent)
    : Page("Applications", "Every app currently using the network", parent),
      scanner_(scanner) {
    auto* search = new SearchBox("Filter applications...", this);
    setHeaderWidget(search);

    auto* card = new Card(this);
    table_ = new DataTable(card);
    table_->setSourceModel(model);
    auto* hh = table_->horizontalHeader();
    hh->setStretchLastSection(false);
    hh->resizeSection(AppTableModel::ColApp, 240);
    hh->setSectionResizeMode(AppTableModel::ColPath, QHeaderView::Stretch);
    hh->setSectionResizeMode(AppTableModel::ColOpen, QHeaderView::Fixed);
    hh->setSectionResizeMode(AppTableModel::ColScan, QHeaderView::Fixed);
    hh->resizeSection(AppTableModel::ColOpen, 46);
    hh->resizeSection(AppTableModel::ColScan, 46);
    card->addBodyWidget(table_, 1);

    connect(search, &SearchBox::textChanged, table_, &DataTable::setFilterText);

    // Open-location / VirusTotal actions.
    connect(table_, &DataTable::clicked, this, [this](const QModelIndex& index) {
        const QString path = index.data(AppTableModel::PathRole).toString();
        if (path.isEmpty()) return;
        if (index.column() == AppTableModel::ColOpen) {
            emit openLocationRequested(path);
        } else if (index.column() == AppTableModel::ColScan && scanner_) {
            const QString name = index.siblingAtColumn(AppTableModel::ColApp).data().toString();
            scanner_->scanFile(name, path);
        }
    });

    contentLayout()->addWidget(card, 1);
}

} // namespace netmon::ui
