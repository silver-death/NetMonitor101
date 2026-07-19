#include "QtUI/widgets/TitleBar.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"
#include "QtUI/widgets/IconButton.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QStyleOption>
#include <QWindow>

namespace netmon::ui {

TitleBar::TitleBar(QWidget* parent) : QWidget(parent) {
    setObjectName("TitleBar");
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(44);

    const Palette& p = ThemeManager::instance().palette();

    logoLabel_ = new QLabel(this);
    logoLabel_->setPixmap(SvgIconProvider::instance().pixmap(
        "logo", p.accent, QSize(20, 20), devicePixelRatioF()));

    titleLabel_ = new QLabel("NetMonitor", this);
    titleLabel_->setObjectName("AppTitle");

    settingsButton_ = new IconButton("settings", this);
    minButton_ = new IconButton("win-minimize", this);
    maxButton_ = new IconButton("win-maximize", this);
    closeButton_ = new IconButton("win-close", this);
    closeButton_->setDangerHover(true);

    for (auto* b : {minButton_, maxButton_, closeButton_}) {
        b->setFixedSize(46, 32);
        b->setIconSize(QSize(16, 16));
    }
    settingsButton_->setFixedSize(38, 32);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(14, 0, 8, 0);
    layout->setSpacing(6);
    layout->addWidget(logoLabel_);
    layout->addSpacing(4);
    layout->addWidget(titleLabel_);
    layout->addStretch(1);
    layout->addWidget(settingsButton_);
    layout->addSpacing(4);
    layout->addWidget(minButton_);
    layout->addWidget(maxButton_);
    layout->addWidget(closeButton_);

    connect(settingsButton_, &IconButton::clicked, this, &TitleBar::settingsRequested);
    connect(minButton_, &IconButton::clicked, this, [this] { window()->showMinimized(); });
    connect(maxButton_, &IconButton::clicked, this, &TitleBar::toggleMaximize);
    connect(closeButton_, &IconButton::clicked, this, [this] { window()->close(); });
}

void TitleBar::setTitle(const QString& title) {
    titleLabel_->setText(title);
}

void TitleBar::toggleMaximize() {
    QWidget* w = window();
    if (w->isMaximized()) {
        w->showNormal();
    } else {
        w->showMaximized();
    }
    refreshMaximizeIcon();
}

void TitleBar::refreshMaximizeIcon() {
    maxButton_->setIconName(window()->isMaximized() ? "win-restore" : "win-maximize");
}

void TitleBar::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        dragging_ = true;
        dragStartPos_ = event->globalPosition().toPoint();
        windowStartPos_ = window()->frameGeometry().topLeft();
    }
}

void TitleBar::mouseMoveEvent(QMouseEvent* event) {
    if (!dragging_) return;

    // Restore from maximized when dragging, keeping the cursor over the bar.
    if (window()->isMaximized()) {
        window()->showNormal();
        refreshMaximizeIcon();
    }
    const QPoint delta = event->globalPosition().toPoint() - dragStartPos_;
    window()->move(windowStartPos_ + delta);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        toggleMaximize();
    }
}

void TitleBar::paintEvent(QPaintEvent*) {
    // Draw the stylesheet-defined background (objectName "TitleBar").
    QStyleOption opt;
    opt.initFrom(this);
    QPainter painter(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &painter, this);
}

} // namespace netmon::ui
