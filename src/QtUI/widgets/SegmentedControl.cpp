#include "QtUI/widgets/SegmentedControl.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>

#include <algorithm>

namespace netmon::ui {

SegmentedControl::SegmentedControl(QWidget* parent) : QWidget(parent) {
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
}

QSize SegmentedControl::sizeHint() const {
    return QSize(segmentWidth_ * std::max(1, static_cast<int>(segments_.size())) + 8,
                 segmentHeight_ + 8);
}

void SegmentedControl::addSegment(const QString& iconName, const QString& tooltip) {
    segments_.push_back({iconName, tooltip});
    setFixedSize(sizeHint());
    update();
}

void SegmentedControl::setCurrentIndex(int index) {
    if (index < 0 || index >= segments_.size() || index == current_) return;
    current_ = index;

    auto* anim = new QPropertyAnimation(this, "indicator", this);
    anim->setDuration(220);
    anim->setStartValue(indicator_);
    anim->setEndValue(static_cast<qreal>(index));
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);

    emit currentChanged(index);
}

void SegmentedControl::setIndicator(qreal pos) {
    indicator_ = pos;
    update();
}

int SegmentedControl::segmentAt(int x) const {
    const int idx = (x - 4) / segmentWidth_;
    return (idx >= 0 && idx < segments_.size()) ? idx : -1;
}

void SegmentedControl::mouseReleaseEvent(QMouseEvent* event) {
    const int idx = segmentAt(static_cast<int>(event->position().x()));
    if (idx >= 0) setCurrentIndex(idx);
}

void SegmentedControl::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Track container.
    QRectF track = rect().adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(QPen(p.border, 1));
    painter.setBrush(p.windowBackground);
    painter.drawRoundedRect(track, p.radiusSmall + 1, p.radiusSmall + 1);

    // Sliding accent pill behind the active segment.
    const qreal pillX = 4 + indicator_ * segmentWidth_;
    QRectF pill(pillX, 4, segmentWidth_, height() - 8);
    QColor pillColor = p.accent; pillColor.setAlphaF(0.16f);
    painter.setPen(Qt::NoPen);
    painter.setBrush(pillColor);
    painter.drawRoundedRect(pill, p.radiusSmall, p.radiusSmall);

    // Icons.
    for (int i = 0; i < segments_.size(); ++i) {
        const bool active = i == current_;
        const QColor color = active ? p.accent : p.textSecondary;
        const QSize iconSize(18, 18);
        const QPixmap pm = SvgIconProvider::instance().pixmap(
            segments_[i].iconName, color, iconSize, devicePixelRatioF());
        const QPointF at(4 + i * segmentWidth_ + (segmentWidth_ - iconSize.width()) / 2.0,
                         (height() - iconSize.height()) / 2.0);
        painter.drawPixmap(at, pm);
    }
}

} // namespace netmon::ui
