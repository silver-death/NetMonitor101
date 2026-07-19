#include "QtUI/widgets/GraphWidget.h"

#include "QtUI/theme/ThemeManager.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include <algorithm>

namespace netmon::ui {

GraphWidget::GraphWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(160);
    setAttribute(Qt::WA_StyledBackground, false);
}

int GraphWidget::addSeries(const QString& name, const QColor& color, bool filled) {
    series_.push_back(Series{name, color, {}, filled});
    return static_cast<int>(series_.size()) - 1;
}

void GraphWidget::setSeriesData(int seriesId, const QVector<double>& points) {
    if (seriesId < 0 || seriesId >= series_.size()) return;
    series_[seriesId].points = points;
    update();
}

void GraphWidget::pushPoint(int seriesId, double value) {
    if (seriesId < 0 || seriesId >= series_.size()) return;
    auto& pts = series_[seriesId].points;
    pts.push_back(value);
    while (pts.size() > maxPoints_) pts.removeFirst();
    update();
}

void GraphWidget::clear() {
    for (auto& s : series_) s.points.clear();
    update();
}

void GraphWidget::setValueRange(double min, double max) {
    valueMin_ = min;
    valueMax_ = max;
    autoRange_ = (min == 0.0 && max == 0.0);
    update();
}

void GraphWidget::setViewRange(double start, double end) {
    viewStart_ = std::clamp(start, 0.0, 1.0);
    viewEnd_ = std::clamp(end, viewStart_ + 0.01, 1.0);
    update();
}

void GraphWidget::setAnimationPhase(qreal phase) {
    animationPhase_ = phase;
    update();
}

QPair<double, double> GraphWidget::effectiveRange() const {
    if (!autoRange_) return {valueMin_, valueMax_};
    double lo = 0.0, hi = 1.0;
    bool first = true;
    for (const auto& s : series_) {
        for (double v : s.points) {
            if (first) { lo = hi = v; first = false; }
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
    }
    double span = hi - lo;
    if (span < 1e-9) { lo -= 1.0; hi += 1.0; span = 2.0; }
    const double pad = span * 0.35; // headroom both sides so lines don't hug edges
    return {lo - pad, hi + pad};
}

void GraphWidget::loadPlaceholderData(int samples) {
    for (int s = 0; s < series_.size(); ++s) {
        QVector<double> pts;
        pts.reserve(samples);
        const double phase = s * 1.7;
        for (int i = 0; i < samples; ++i) {
            const double t = static_cast<double>(i) / samples;
            // Layered sines + a little variation; purely decorative.
            double v = 0.5 + 0.32 * std::sin(t * 6.28318 * 1.5 + phase)
                           + 0.12 * std::sin(t * 6.28318 * 4.0 + phase * 2.0);
            pts.push_back(std::clamp(v, 0.02, 0.98));
        }
        series_[s].points = pts;
    }
    update();
}

void GraphWidget::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area = rect().adjusted(2, 6, -2, -4);

    // Horizontal grid lines.
    QPen gridPen(p.border);
    gridPen.setWidthF(1.0);
    painter.setPen(gridPen);
    const int gridLines = 4;
    for (int i = 0; i <= gridLines; ++i) {
        const double y = area.top() + area.height() * i / gridLines;
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }

    const auto [lo, hi] = effectiveRange();
    const double span = hi - lo;

    auto mapPoint = [&](int index, int count, double value) -> QPointF {
        const double xNorm = count <= 1 ? 0.0 : static_cast<double>(index) / (count - 1);
        // Apply the (future zoom/pan) view window.
        const double viewX = viewStart_ + xNorm * (viewEnd_ - viewStart_);
        const double x = area.left() + viewX * area.width();
        const double yNorm = span > 0 ? (value - lo) / span : 0.0;
        const double y = area.bottom() - yNorm * area.height();
        return QPointF(x, y);
    };

    for (const auto& s : series_) {
        if (s.points.size() < 2) continue;
        const int n = s.points.size();

        // Smooth the series with a midpoint-quadratic curve so flat-ish data
        // still reads as a flowing line rather than a jagged polyline.
        std::vector<QPointF> pts;
        pts.reserve(n);
        for (int i = 0; i < n; ++i) pts.push_back(mapPoint(i, n, s.points[i]));

        QPainterPath line(pts[0]);
        for (int i = 1; i < n; ++i) {
            const QPointF mid((pts[i - 1].x() + pts[i].x()) / 2.0,
                              (pts[i - 1].y() + pts[i].y()) / 2.0);
            line.quadTo(pts[i - 1], mid);
        }
        line.lineTo(pts[n - 1]);

        if (s.filled) {
            QPainterPath fill = line;
            fill.lineTo(mapPoint(n - 1, n, s.points[n - 1]).x(), area.bottom());
            fill.lineTo(mapPoint(0, n, s.points[0]).x(), area.bottom());
            fill.closeSubpath();

            // Richer three-stop gradient wash under the curve.
            QLinearGradient grad(0, area.top(), 0, area.bottom());
            QColor top = s.color;    top.setAlphaF(0.38f);
            QColor mid = s.color;    mid.setAlphaF(0.12f);
            QColor bottom = s.color; bottom.setAlphaF(0.0f);
            grad.setColorAt(0.0, top);
            grad.setColorAt(0.55, mid);
            grad.setColorAt(1.0, bottom);
            painter.setPen(Qt::NoPen);
            painter.setBrush(grad);
            painter.drawPath(fill);
        }

        // Soft glow: a wide, translucent stroke beneath the crisp line.
        QColor glow = s.color; glow.setAlphaF(0.22f);
        QPen glowPen(glow);
        glowPen.setWidthF(5.5);
        glowPen.setJoinStyle(Qt::RoundJoin);
        glowPen.setCapStyle(Qt::RoundCap);
        painter.setPen(glowPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(line);

        // Crisp gradient line on top (subtle horizontal color shift).
        QLinearGradient lineGrad(area.left(), 0, area.right(), 0);
        lineGrad.setColorAt(0.0, s.color.lighter(112));
        lineGrad.setColorAt(1.0, s.color);
        QPen linePen(QBrush(lineGrad), 2.2);
        linePen.setJoinStyle(Qt::RoundJoin);
        linePen.setCapStyle(Qt::RoundCap);
        painter.setPen(linePen);
        painter.drawPath(line);
    }
}

} // namespace netmon::ui
