#pragma once

#include "QtUI/pages/Page.h"

namespace netmon::ui {

// Working appearance & monitoring settings: light/dark theme toggle, accent
// color swatches, and the connection poll interval. Everything applies
// immediately through ThemeManager / signals.
class SettingsPage : public Page {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);

signals:
    void pollIntervalChanged(int intervalMs);
};

} // namespace netmon::ui
