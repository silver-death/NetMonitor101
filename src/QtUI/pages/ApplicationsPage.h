#pragma once

#include "QtUI/pages/Page.h"

class QAbstractItemModel;

namespace netmon::ui {

class DataTable;
class VirusTotalScanner;

// Live per-application network activity: every app with open sockets, its
// real icon, connection/TCP/UDP/process counts, and executable path.
// Searchable and sortable. Each row offers a VirusTotal "Scan" action that
// looks up the executable's hash (result arrives as a system notification).
class ApplicationsPage : public Page {
    Q_OBJECT
public:
    ApplicationsPage(QAbstractItemModel* model, VirusTotalScanner* scanner,
                     QWidget* parent = nullptr);

signals:
    void openLocationRequested(const QString& path);

private:
    DataTable* table_ = nullptr;
    VirusTotalScanner* scanner_ = nullptr;
};

} // namespace netmon::ui
