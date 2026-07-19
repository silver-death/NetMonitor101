#include "QtUI/widgets/TopNav.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/widgets/TopTabButton.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QStyleOption>

namespace netmon::ui {

TopNav::TopNav(QWidget* parent) : QWidget(parent) {
    setObjectName("TopNav");
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(56);

    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(16, 0, 16, 0);
    layout_->setSpacing(4);
    layout_->addStretch(1);
    layout_->addStretch(1); // tabs get inserted between the two stretches
}

void TopNav::addTab(const QString& iconName, const QString& label, int pageIndex) {
    auto* tab = new TopTabButton(iconName, label, pageIndex, this);
    connect(tab, &TopTabButton::activated, this, [this](int index) {
        setCurrentIndex(index);
        emit pageSelected(index);
    });
    // Insert before the trailing stretch so the group stays centered.
    layout_->insertWidget(layout_->count() - 1, tab);
    tabs_.push_back(tab);
    if (tabs_.size() == 1) tab->setSelected(true);
}

void TopNav::setCurrentIndex(int pageIndex) {
    for (auto* tab : tabs_) {
        tab->setSelected(tab->pageIndex() == pageIndex);
    }
}

void TopNav::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QStyleOption opt;
    opt.initFrom(this);
    QPainter painter(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &painter, this);

    // Hairline separator at the bottom edge.
    painter.setPen(p.border);
    painter.drawLine(0, height() - 1, width(), height() - 1);
}

} // namespace netmon::ui
