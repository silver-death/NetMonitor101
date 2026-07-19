#include "QtUI/widgets/Sidebar.h"

#include "QtUI/widgets/NavButton.h"

#include <QLabel>
#include <QVBoxLayout>

namespace netmon::ui {

Sidebar::Sidebar(QWidget* parent) : QWidget(parent) {
    setObjectName("Sidebar");
    setFixedWidth(232);

    layout_ = new QVBoxLayout(this);
    layout_->setContentsMargins(12, 14, 12, 14);
    layout_->setSpacing(4);
    // Trailing stretch keeps nav items anchored to the top; new items are
    // inserted before it.
    layout_->addStretch(1);
}

void Sidebar::addSection(const QString& title) {
    auto* label = new QLabel(title.toUpper(), this);
    label->setObjectName("SidebarSection");
    const int insertAt = layout_->count() - 1;
    layout_->insertSpacing(insertAt, 8);
    layout_->insertWidget(layout_->count() - 1, label);
}

void Sidebar::addItem(const QString& iconName, const QString& label, int pageIndex) {
    auto* button = new NavButton(iconName, label, pageIndex, this);
    connect(button, &NavButton::activated, this, [this](int index) {
        setCurrentIndex(index);
        emit pageSelected(index);
    });
    layout_->insertWidget(layout_->count() - 1, button);
    buttons_.push_back(button);

    // First item added starts selected.
    if (buttons_.size() == 1) {
        button->setSelected(true);
    }
}

void Sidebar::setCurrentIndex(int pageIndex) {
    for (auto* button : buttons_) {
        button->setSelected(button->pageIndex() == pageIndex);
    }
}

} // namespace netmon::ui
