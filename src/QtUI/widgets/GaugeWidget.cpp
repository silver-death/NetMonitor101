#include "QtUI/widgets/GaugeWidget.h"

#include "QtUI/theme/ThemeManager.h"

#include <QConicalGradient>
#include <QPainter>
#include <QPropertyAnimation>
#include <QtMath>

#include <algorithm>

namespace netmon::ui {

GaugeWidget::GaugeWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(150, 96);
}

void GaugeWidget::setValue(qint64 value, qint64 scaleMax) {
    value_ = value;
    const qreal target = scaleMax > 0
        ? std::min(1.0, static_cast<qreal>(value) / static_cast<qreal>(scaleMax))
        : 0.0;

    auto* anim = new QPropertyAnimation(this, "fraction", this);
    anim->setDuration(600);
    anim->setStartValue(fraction_);
    anim->setEndValue(target);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void GaugeWidget::setCaption(const QString& caption) {
    caption_ = caption;
    update();
}

void GaugeWidget::setFraction(qreal f) {
    fraction_ = f;
    update();
}

void GaugeWidget::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Arc geometry: a ~220-degree sweep opening at the bottom. Radius is
    // sized so the full arc (which reaches the top of the circle) fits.
    const qreal penW = 9.0;
    const qreal pad = penW / 2 + 4;
    const qreal radius = std::min((width() - 2 * pad) / 2.0, (height() - 2 * pad) / 1.34);
    const qreal diameter = radius * 2.0;
    QRectF arcRect(0, 0, diameter, diameter);
    arcRect.moveCenter(QPointF(width() / 2.0, pad + radius));

    constexpr int startAngle = 200;  // degrees (Qt: 0 = 3 o'clock, CCW+)
    constexpr int sweep = -220;      // clockwise

    // Track.
    QPen trackPen(p.border, penW, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(trackPen);
    painter.drawArc(arcRect, startAngle * 16, sweep * 16);

    // Value arc with a teal->cyan conical gradient, over a soft glow pass
    // (same arc, wider pen, low alpha) so the dial reads as lit glass.
    if (fraction_ > 0.001) {
        const int span = static_cast<int>(sweep * fraction_) * 16;

        QColor glow = p.accent;
        glow.setAlphaF(0.28);
        painter.setPen(QPen(glow, penW + 7, Qt::SolidLine, Qt::RoundCap));
        painter.drawArc(arcRect, startAngle * 16, span);

        QConicalGradient grad(arcRect.center(), startAngle);
        grad.setColorAt(0.0, p.accent);
        grad.setColorAt(0.35, QColor("#22D3EE"));
        grad.setColorAt(0.7, p.accent);
        QPen valuePen(QBrush(grad), penW, Qt::SolidLine, Qt::RoundCap);
        painter.setPen(valuePen);
        painter.drawArc(arcRect, startAngle * 16, span);
    }

    // Centered value.
    QFont valueFont = font();
    valueFont.setPixelSize(24);
    valueFont.setWeight(QFont::Bold);
    painter.setFont(valueFont);
    painter.setPen(p.textPrimary);
    const QRectF valueRect(0, arcRect.center().y() - 26, width(), 32);
    painter.drawText(valueRect, Qt::AlignCenter, QString::number(value_));

    // Caption below the value.
    QFont capFont = font();
    capFont.setPixelSize(10);
    capFont.setWeight(QFont::DemiBold);
    capFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
    painter.setFont(capFont);
    painter.setPen(p.textMuted);
    const QRectF capRect(0, arcRect.center().y() + 2, width(), 16);
    painter.drawText(capRect, Qt::AlignCenter, caption_.toUpper());
}

} // namespace netmon::ui
