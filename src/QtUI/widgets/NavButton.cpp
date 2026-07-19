#include "QtUI/widgets/NavButton.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"

#include <QFont>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>

namespace netmon::ui {

NavButton::NavButton(QString iconName, QString label, int pageIndex, QWidget* parent)
    : QWidget(parent),
      iconName_(std::move(iconName)),
      label_(std::move(label)),
      pageIndex_(pageIndex) {
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setFixedHeight(42);
}

void NavButton::setSelected(bool selected) {
    if (selected_ == selected) return;
    selected_ = selected;
    animate("selection", selected ? 1.0 : 0.0, 200);
}

void NavButton::setHover(qreal value) { hover_ = value; update(); }
void NavButton::setSelection(qreal value) { selection_ = value; update(); }

void NavButton::animate(const char* prop, qreal to, int ms) {
    auto* anim = new QPropertyAnimation(this, prop, this);
    anim->setDuration(ms);
    anim->setEndValue(to);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void NavButton::enterEvent(QEnterEvent*) { animate("hover", 1.0, 140); }
void NavButton::leaveEvent(QEvent*) { animate("hover", 0.0, 140); }

void NavButton::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        emit activated(pageIndex_);
    }
}

void NavButton::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect().adjusted(8, 3, -8, -3);

    // Background: blend hover + selection wash.
    QColor bg = p.accent;
    qreal bgAlpha = selection_ * 0.16 + hover_ * 0.06;
    if (bgAlpha > 0.001) {
        bg.setAlphaF(bgAlpha);
        painter.setPen(Qt::NoPen);
        painter.setBrush(bg);
        painter.drawRoundedRect(r, p.radiusSmall, p.radiusSmall);
    }

    // Selection pill on the left edge.
    if (selection_ > 0.01) {
        QColor pill = p.accent;
        const qreal h = r.height() * 0.55 * selection_;
        const QRectF pillRect(r.left() - 2, r.center().y() - h / 2, 3.5, h);
        painter.setBrush(pill);
        painter.drawRoundedRect(pillRect, 2, 2);
    }

    // Icon + label color interpolates toward accent when selected.
    QColor fg = p.textSecondary;
    if (selected_) fg = p.accent;
    else if (hover_ > 0.01) fg = p.textPrimary;

    const QSize iconSize(19, 19);
    const QPixmap pm = SvgIconProvider::instance().pixmap(
        iconName_, fg, iconSize, devicePixelRatioF());
    painter.drawPixmap(QPointF(r.left() + 12, r.center().y() - iconSize.height() / 2.0), pm);

    QFont font = painter.font();
    font.setPixelSize(13);
    font.setWeight(selected_ ? QFont::DemiBold : QFont::Normal);
    painter.setFont(font);
    painter.setPen(fg);
    painter.drawText(QRectF(r.left() + 42, r.top(), r.width() - 46, r.height()),
                     Qt::AlignVCenter | Qt::AlignLeft, label_);
}

} // namespace netmon::ui
