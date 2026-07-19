#include "QtUI/pages/AlertsPage.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"
#include "QtUI/widgets/Card.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

namespace netmon::ui {

namespace {
constexpr int kMaxAlerts = 100;
}

AlertsPage::AlertsPage(QWidget* parent)
    : Page("Alerts", "Notable network activity on this machine", parent) {
    auto* card = new Card(this);

    auto* scroll = new QScrollArea(card);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->viewport()->setAutoFillBackground(false);

    auto* host = new QWidget(scroll);
    host->setAutoFillBackground(false);
    feedLayout_ = new QVBoxLayout(host);
    feedLayout_->setContentsMargins(0, 0, 8, 0);
    feedLayout_->setSpacing(0);

    emptyLabel_ = new QLabel("No alerts yet. New apps using the network will appear here.", host);
    emptyLabel_->setObjectName("CardCaption");
    feedLayout_->addWidget(emptyLabel_);
    feedLayout_->addStretch(1);

    scroll->setWidget(host);
    card->addBodyWidget(scroll, 1);
    contentLayout()->addWidget(card, 1);
}

void AlertsPage::addAlert(const QString& message) {
    const Palette& p = ThemeManager::instance().palette();
    emptyLabel_->setVisible(false);

    auto* row = new QWidget(this);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(4, 10, 4, 10);
    layout->setSpacing(12);

    auto* icon = new QLabel(row);
    icon->setPixmap(SvgIconProvider::instance().pixmap(
        "alerts", p.warning, QSize(16, 16), devicePixelRatioF()));
    layout->addWidget(icon);

    auto* text = new QLabel(message, row);
    text->setWordWrap(true);
    layout->addWidget(text, 1);

    auto* when = new QLabel(QDateTime::currentDateTime().toString("hh:mm:ss"), row);
    when->setObjectName("CardCaption");
    layout->addWidget(when);

    // Newest on top.
    feedLayout_->insertWidget(0, row);
    ++count_;

    // Trim the oldest entries. Layout order is:
    // [newest ... oldest, emptyLabel, stretch] -> oldest is at count-3.
    while (count_ > kMaxAlerts && feedLayout_->count() >= 3) {
        QLayoutItem* item = feedLayout_->takeAt(feedLayout_->count() - 3);
        if (item == nullptr) break;
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
        --count_;
    }
}

} // namespace netmon::ui
