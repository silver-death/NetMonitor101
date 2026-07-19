#include "QtUI/widgets/MeterBar.h"

#include "QtUI/theme/ThemeManager.h"

#include <QPainter>
#include <QPropertyAnimation>

#include <algorithm>

namespace netmon::ui {

MeterBar::MeterBar(const QString& label, const QColor& color, QWidget* parent)
    : QWidget(parent), label_(label), color_(color) {}

QSize MeterBar::sizeHint() const {
    return QSize(200, 46);
}

void MeterBar::setValue(qint64 value, qint64 scaleMax) {
    value_ = value;
    const qreal target = scaleMax > 0
        ? static_cast<qreal>(value) / static_cast<qreal>(scaleMax) : 0.0;
    auto* anim = new QPropertyAnimation(this, "fraction", this);
    anim->setDuration(500);
    anim->setStartValue(fraction_);
    anim->setEndValue(target);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MeterBar::setFraction(qreal f) {
    fraction_ = f;
    update();
}

void MeterBar::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Caption + value on the top line.
    QFont labelFont = font();
    labelFont.setPixelSize(11);
    labelFont.setWeight(QFont::DemiBold);
    labelFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.6);
    painter.setFont(labelFont);
    painter.setPen(p.textMuted);
    painter.drawText(QRect(0, 0, width(), 18), Qt::AlignVCenter | Qt::AlignLeft,
                     label_.toUpper());

    QFont valueFont = font();
    valueFont.setPixelSize(12);
    valueFont.setWeight(QFont::DemiBold);
    painter.setFont(valueFont);
    painter.setPen(p.textPrimary);
    painter.drawText(QRect(0, 0, width(), 18), Qt::AlignVCenter | Qt::AlignRight,
                     QString::number(value_));

    // Track + gradient fill.
    const qreal barY = 26;
    const qreal barH = 6;
    painter.setPen(Qt::NoPen);
    painter.setBrush(p.border);
    painter.drawRoundedRect(QRectF(0, barY, width(), barH), barH / 2, barH / 2);

    const qreal fillW = width() * std::clamp<qreal>(fraction_, 0.0, 1.0);
    if (fillW > 1.0) {
        QLinearGradient g(0, 0, fillW, 0);
        QColor c1 = color_; c1.setAlphaF(0.75f);
        g.setColorAt(0.0, c1);
        g.setColorAt(1.0, color_);
        painter.setBrush(g);
        painter.drawRoundedRect(QRectF(0, barY, fillW, barH), barH / 2, barH / 2);

        // Soft glow around the leading tip so the bar reads as a lit filament.
        QColor glow = color_;
        glow.setAlphaF(0.45);
        QRadialGradient rg(QPointF(fillW - barH / 2, barY + barH / 2), 11);
        rg.setColorAt(0.0, glow);
        glow.setAlphaF(0.0);
        rg.setColorAt(1.0, glow);
        painter.setBrush(rg);
        painter.drawEllipse(QPointF(fillW - barH / 2, barY + barH / 2), 11, 11);
    }
}

} // namespace netmon::ui
