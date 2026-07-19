#pragma once

#include "QtUI/pages/Page.h"

class QVBoxLayout;
class QLabel;

namespace netmon::ui {

// Chronological feed of notable events (currently: apps newly seen using
// the network). Newest first, capped to a rolling window.
class AlertsPage : public Page {
    Q_OBJECT
public:
    explicit AlertsPage(QWidget* parent = nullptr);

public slots:
    void addAlert(const QString& message);

private:
    QVBoxLayout* feedLayout_ = nullptr;
    QLabel* emptyLabel_ = nullptr;
    int count_ = 0;
};

} // namespace netmon::ui
