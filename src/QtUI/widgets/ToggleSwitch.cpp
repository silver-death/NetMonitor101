#include "QtUI/widgets/ToggleSwitch.h"

#include "QtUI/theme/ThemeManager.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPropertyAnimation>

namespace netmon::ui {

namespace {
constexpr int kTrackW = 44;
constexpr int kTrackH = 24;
constexpr int kKnob = 18;   // knob diameter
constexpr int kPad = 3;     // inset of knob from track edge
constexpr int kGap = 14;    // space between label and switch
constexpr int kHeight = 28;
} // namespace

ToggleSwitch::ToggleSwitch(const QString& text, QWidget* parent)
    : QAbstractButton(parent) {
    setText(text);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::TabFocus);

    connect(this, &QAbstractButton::toggled, this,
            [this](bool on) { animateTo(on ? 1.0 : 0.0); });
}

QSize ToggleSwitch::sizeHint() const {
    const int textW = text().isEmpty()
        ? 0
        : QFontMetrics(font()).horizontalAdvance(text()) + kGap;
    return QSize(textW + kTrackW, kHeight);
}

void ToggleSwitch::setPosition(qreal v) {
    position_ = v;
    update();
}

void ToggleSwitch::animateTo(qreal to) {
    auto* a = new QPropertyAnimation(this, "position", this);
    a->setDuration(160);
    a->setEndValue(to);
    a->setEasingCurve(QEasingCurve::OutCubic);
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

void ToggleSwitch::enterEvent(QEnterEvent*) { hover_ = 1.0; update(); }
void ToggleSwitch::leaveEvent(QEvent*) { hover_ = 0.0; update(); }

void ToggleSwitch::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Label on the left, vertically centered.
    if (!text().isEmpty()) {
        painter.setPen(p.textPrimary);
        painter.drawText(QRect(0, 0, width() - kTrackW - kGap, height()),
                         Qt::AlignVCenter | Qt::AlignLeft, text());
    }

    // Track, right-aligned.
    const int tx = width() - kTrackW;
    const int ty = (height() - kTrackH) / 2;
    const QRectF track(tx, ty, kTrackW, kTrackH);

    // Off track uses the surface/border tone; blends to accent as it turns on.
    QColor off = p.borderStrong;
    QColor on = p.accent;
    QColor trackColor = QColor(
        off.red()   + (on.red()   - off.red())   * position_,
        off.green() + (on.green() - off.green()) * position_,
        off.blue()  + (on.blue()  - off.blue())  * position_,
        255);
    painter.setPen(Qt::NoPen);
    painter.setBrush(trackColor);
    painter.drawRoundedRect(track, kTrackH / 2.0, kTrackH / 2.0);

    // Focus/hover ring for keyboard accessibility.
    if (hasFocus() || hover_ > 0.01) {
        QColor ring = p.accent;
        ring.setAlphaF(hasFocus() ? 0.55 : 0.25 * hover_);
        QPen pen(ring, hasFocus() ? 2.0 : 1.5);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(track.adjusted(-1, -1, 1, 1), kTrackH / 2.0 + 1,
                                kTrackH / 2.0 + 1);
    }

    // Knob slides from left to right as position goes 0 -> 1.
    const qreal travel = kTrackW - kKnob - 2 * kPad;
    const qreal kx = tx + kPad + travel * position_;
    const qreal ky = ty + kPad;
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#FFFFFF"));
    painter.drawEllipse(QRectF(kx, ky, kKnob, kKnob));
}

} // namespace netmon::ui
