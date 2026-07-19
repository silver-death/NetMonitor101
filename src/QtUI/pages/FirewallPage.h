#pragma once

#include "QtUI/pages/Page.h"

class QLabel;

namespace netmon::ui {

// Live Windows Firewall status (read-only): per-profile enabled state and
// rule counts, queried through INetFwPolicy2. Rule editing requires
// elevation and is intentionally not implemented yet.
class FirewallPage : public Page {
    Q_OBJECT
public:
    explicit FirewallPage(QWidget* parent = nullptr);

public slots:
    void refresh();

private:
    QLabel* domainValue_ = nullptr;
    QLabel* privateValue_ = nullptr;
    QLabel* publicValue_ = nullptr;
    QLabel* rulesValue_ = nullptr;
    QLabel* enabledRulesValue_ = nullptr;
};

} // namespace netmon::ui
