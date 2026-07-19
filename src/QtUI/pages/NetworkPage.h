#pragma once

#include "QtUI/pages/Page.h"

class QVBoxLayout;

namespace netmon::ui {

// Real network adapters (via GetAdaptersAddresses): name, description,
// state, link speed, and addresses, one card per adapter. Refreshes on a
// slow timer -- adapters rarely change.
class NetworkPage : public Page {
    Q_OBJECT
public:
    explicit NetworkPage(QWidget* parent = nullptr);

public slots:
    void refresh();

private:
    QVBoxLayout* listLayout_ = nullptr;
};

} // namespace netmon::ui
