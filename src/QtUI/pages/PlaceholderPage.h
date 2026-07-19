#pragma once

#include "QtUI/pages/Page.h"

namespace netmon::ui {

// Generic "coming soon" page for sections whose features aren't built yet
// (Applications, Network, Firewall, Alerts, Settings). Shows a centered
// themed icon and a short message so navigation feels complete.
class PlaceholderPage : public Page {
    Q_OBJECT
public:
    PlaceholderPage(const QString& title, const QString& subtitle,
                    const QString& iconName, QWidget* parent = nullptr);
};

} // namespace netmon::ui
