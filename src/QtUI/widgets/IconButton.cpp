#include "QtUI/widgets/IconButton.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>

namespace netmon::ui {

IconButton::IconButton(QString iconName, QWidget* parent)
    : QWidget(parent), iconName_(std::move(iconName)) {
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setMinimumSize(36, 32);
}

void IconButton::setIconName(QString iconName) {
    iconName_ = std::move(iconName);
    update();
}

void IconButton::setIconSize(QSize size) {
    iconSize_ = size;
    update();
}

void IconButton::setDangerHover(bool danger) {
    danger_ = danger;
}

void IconButton::setHover(qreal value) {
    hover_ = value;
    update();
}

void IconButton::animateHover(qreal target) {
    auto* anim = new QPropertyAnimation(this, "hover", this);
    anim->setDuration(140);
    anim->setStartValue(hover_);
    anim->setEndValue(target);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void IconButton::enterEvent(QEnterEvent*) { animateHover(1.0); }
void IconButton::leaveEvent(QEvent*) { animateHover(0.0); }

void IconButton::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        pressed_ = true;
        update();
    }
}

void IconButton::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && pressed_) {
        pressed_ = false;
        update();
        if (rect().contains(event->pos())) {
            emit clicked();
        }
    }
}

void IconButton::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Hover / press background. Danger buttons (close) wash to red; the
    // rest to the neutral hover surface. Alpha follows the animated amount.
    if (hover_ > 0.01 || pressed_) {
        QColor bg = danger_ ? p.error : p.cardHover;
        bg.setAlphaF(pressed_ ? 0.9 : hover_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(bg);
        painter.drawRoundedRect(rect(), p.radiusSmall, p.radiusSmall);
    }

    // Icon: white on danger (red) hover, otherwise themed text color.
    QColor iconColor = p.textSecondary;
    if (danger_ && hover_ > 0.5) iconColor = QColor(Qt::white);
    else if (hover_ > 0.01) iconColor = p.textPrimary;

    const QPixmap pm = SvgIconProvider::instance().pixmap(
        iconName_, iconColor, iconSize_, devicePixelRatioF());
    // Subtle press "squish" for tactile feedback (scale ~0.87 while held).
    const qreal scale = pressed_ ? 0.87 : 1.0;
    const QSizeF drawn = QSizeF(iconSize_) * scale;
    const QRectF target((width() - drawn.width()) / 2.0,
                        (height() - drawn.height()) / 2.0,
                        drawn.width(), drawn.height());
    painter.drawPixmap(target, pm, QRectF(pm.rect()));
}

} // namespace netmon::ui
