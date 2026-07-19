#include "QtUI/widgets/TopTabButton.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>

namespace netmon::ui {

namespace {
constexpr int kIcon = 18;
constexpr int kPadX = 16;
constexpr int kGap = 9;
} // namespace

TopTabButton::TopTabButton(QString iconName, QString label, int pageIndex, QWidget* parent)
    : QWidget(parent),
      iconName_(std::move(iconName)),
      label_(std::move(label)),
      pageIndex_(pageIndex) {
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setFixedHeight(38);
}

QSize TopTabButton::sizeHint() const {
    QFont f = font();
    f.setPixelSize(13);
    f.setWeight(QFont::DemiBold);
    const int textW = QFontMetrics(f).horizontalAdvance(label_);
    return QSize(kPadX * 2 + kIcon + kGap + textW, 38);
}

void TopTabButton::setSelected(bool selected) {
    if (selected_ == selected) return;
    selected_ = selected;
    animate("selection", selected ? 1.0 : 0.0);
}

void TopTabButton::setHover(qreal v) { hover_ = v; update(); }
void TopTabButton::setSelection(qreal v) { selection_ = v; update(); }

void TopTabButton::animate(const char* prop, qreal to) {
    auto* a = new QPropertyAnimation(this, prop, this);
    a->setDuration(180);
    a->setEndValue(to);
    a->setEasingCurve(QEasingCurve::OutCubic);
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

void TopTabButton::enterEvent(QEnterEvent*) { animate("hover", 1.0); }
void TopTabButton::leaveEvent(QEvent*) { animate("hover", 0.0); }

void TopTabButton::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        emit activated(pageIndex_);
    }
}

void TopTabButton::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Pill background (selection + hover blended).
    const qreal bgAlpha = selection_ * 0.16 + hover_ * 0.06;
    if (bgAlpha > 0.001) {
        QColor bg = p.accent;
        bg.setAlphaF(bgAlpha);
        painter.setPen(Qt::NoPen);
        painter.setBrush(bg);
        painter.drawRoundedRect(rect().adjusted(2, 4, -2, -4), p.radiusSmall + 2, p.radiusSmall + 2);
    }

    // Glowing accent indicator under the active tab. It grows from the
    // center as the selection animates in; the wide low-alpha stroke under
    // the crisp line reads as a soft neon glow.
    if (selection_ > 0.01) {
        const qreal maxW = width() * 0.52;
        const qreal lineW = maxW * selection_;
        const qreal cx = width() / 2.0;
        const qreal y = height() - 2.5;

        QColor glow = p.accent;
        glow.setAlphaF(0.30 * selection_);
        painter.setPen(QPen(glow, 5.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(cx - lineW / 2, y), QPointF(cx + lineW / 2, y));

        QColor line = p.accent;
        line.setAlphaF(selection_);
        painter.setPen(QPen(line, 2.4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(cx - lineW / 2, y), QPointF(cx + lineW / 2, y));
    }

    QColor fg = p.textSecondary;
    if (selected_) fg = p.accent;
    else if (hover_ > 0.01) fg = p.textPrimary;

    const int contentW = kIcon + kGap +
        QFontMetrics([this] { QFont f = font(); f.setPixelSize(13); f.setWeight(QFont::DemiBold); return f; }())
            .horizontalAdvance(label_);
    const int startX = (width() - contentW) / 2;
    const int cy = height() / 2;

    const QPixmap pm = SvgIconProvider::instance().pixmap(iconName_, fg, QSize(kIcon, kIcon),
                                                          devicePixelRatioF());
    painter.drawPixmap(QPointF(startX, cy - kIcon / 2.0), pm);

    QFont f = font();
    f.setPixelSize(13);
    f.setWeight(selected_ ? QFont::DemiBold : QFont::Medium);
    painter.setFont(f);
    painter.setPen(fg);
    painter.drawText(QRect(startX + kIcon + kGap, 0, width(), height()),
                     Qt::AlignVCenter | Qt::AlignLeft, label_);
}

} // namespace netmon::ui
