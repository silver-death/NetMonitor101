#include "QtUI/pages/Page.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace netmon::ui {

Page::Page(const QString& title, const QString& subtitle, QWidget* parent) : QWidget(parent) {
    rootLayout_ = new QVBoxLayout(this);
    rootLayout_->setContentsMargins(40, 26, 40, 24);
    rootLayout_->setSpacing(20);

    // Pages may omit the header entirely (empty title) for dense layouts
    // where the toolbar is the topmost element, GlassWire-style.
    if (!title.isEmpty()) {
        headerLayout_ = new QHBoxLayout();
        headerLayout_->setSpacing(12);
        auto* titleBlock = new QVBoxLayout();
        titleBlock->setSpacing(2);
        auto* titleLabel = new QLabel(title, this);
        titleLabel->setObjectName("PageTitle");
        titleBlock->addWidget(titleLabel);
        if (!subtitle.isEmpty()) {
            auto* subtitleLabel = new QLabel(subtitle, this);
            subtitleLabel->setObjectName("PageSubtitle");
            titleBlock->addWidget(subtitleLabel);
        }
        headerLayout_->addLayout(titleBlock);
        headerLayout_->addStretch(1);
        rootLayout_->addLayout(headerLayout_);
    }

    contentLayout_ = new QVBoxLayout();
    contentLayout_->setSpacing(18);
    rootLayout_->addLayout(contentLayout_, 1);
}

void Page::setHeaderWidget(QWidget* widget) {
    if (headerLayout_ != nullptr) {
        headerLayout_->addWidget(widget, 0, Qt::AlignVCenter);
    }
}

} // namespace netmon::ui
