#include "QtUI/widgets/GlassBackground.h"

#include "QtUI/theme/ThemeManager.h"

#include <QPainter>
#include <QRadialGradient>
#include <QResizeEvent>

namespace netmon::ui {

GlassBackground::GlassBackground(QWidget* parent) : QWidget(parent) {
    setObjectName("ContentArea");
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] {
        rebuildCache();
        update();
    });
}

void GlassBackground::resizeEvent(QResizeEvent*) {
    rebuildCache();
}

void GlassBackground::rebuildCache() {
    if (width() <= 0 || height() <= 0) return;

    const Palette& p = ThemeManager::instance().palette();
    const bool dark = ThemeManager::instance().isDarkMode();
    const qreal dpr = devicePixelRatioF();

    cache_ = QPixmap(size() * dpr);
    cache_.setDevicePixelRatio(dpr);

    cache_.fill(Qt::transparent);
    QPainter painter(&cache_);
    painter.setRenderHint(QPainter::Antialiasing, true);
    // A light translucent tint over the acrylic desktop keeps content legible
    // while still letting the blurred background show through.
    // Alpha balances glass against legibility: low enough that the desktop
    // glows through, high enough that text keeps contrast on any wallpaper.
    QColor tint = p.windowBackground;
    tint.setAlpha(dark ? 105 : 115);
    painter.fillRect(rect(), tint);

    const double w = width(), h = height();
    const int alpha = dark ? 48 : 34;
    auto blob = [&](double cx, double cy, double radius, QColor c) {
        c.setAlpha(alpha);
        QRadialGradient g(QPointF(cx, cy), radius);
        g.setColorAt(0.0, c);
        c.setAlpha(0);
        g.setColorAt(1.0, c);
        painter.setBrush(g);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(cx, cy), radius, radius);
    };
    blob(w * 0.08, h * 0.05, w * 0.42, p.accent);
    blob(w * 0.94, h * 0.16, w * 0.40, dark ? QColor("#8B5CF6") : QColor("#2DD4BF"));
    blob(w * 0.50, h * 1.02, w * 0.46, dark ? QColor("#2DD4BF") : QColor("#F472B6"));
}

void GlassBackground::paintEvent(QPaintEvent*) {
    if (cache_.isNull()) rebuildCache();
    QPainter painter(this);
    painter.drawPixmap(0, 0, cache_);
}

} // namespace netmon::ui
