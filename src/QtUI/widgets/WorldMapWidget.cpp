#include "QtUI/widgets/WorldMapWidget.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/CircleFlagProvider.h"

#include <QFile>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QHideEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSvgRenderer>
#include <QTimer>
#include <QtMath>

#include <algorithm>

namespace netmon::ui {

namespace {
// Matches the bundled world.svg (MapSVG geoViewBox + canvas size).
constexpr double MAP_W = 1009.6727, MAP_H = 665.96301;
constexpr double GEO_W = -169.110266, GEO_N = 83.600842, GEO_E = 190.486279, GEO_S = -58.508473;

double mercY(double latDeg) {
    return std::log(std::tan(M_PI / 4.0 + (latDeg * M_PI / 180.0) / 2.0));
}
const double kMercTop = mercY(GEO_N);
const double kMercBot = mercY(GEO_S);
} // namespace

WorldMapWidget::WorldMapWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(300);
    setMouseTracking(true);

    QFile f(":/world.svg");
    if (f.open(QIODevice::ReadOnly)) {
        QByteArray raw = f.readAll();
        // Countries have no fill of their own; inject themeable placeholders.
        raw.replace("<path",
                    "<path fill=\"__LAND__\" stroke=\"__STROKE__\" stroke-width=\"0.5\"");
        svgTemplate_ = raw;
    }
    reloadThemedSvg();

    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] {
        reloadThemedSvg();
        mapCache_ = QPixmap();
        update();
    });

    // ~30 FPS animation loop for the traveling packets + node pulse. Started
    // only while the map is actually visible (see show/hideEvent).
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, [this] {
        phase_ += 0.018;
        if (phase_ > 1.0) phase_ -= 1.0;
        update();
    });
}

void WorldMapWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (timer_) timer_->start(33);
}

void WorldMapWidget::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    if (timer_) timer_->stop();
}

WorldMapWidget::~WorldMapWidget() = default;

void WorldMapWidget::reloadThemedSvg() {
    if (svgTemplate_.isEmpty()) return;
    const bool dark = ThemeManager::instance().isDarkMode();
    const QByteArray land = dark ? "#26303F" : "#DBE3F0";
    const QByteArray stroke = dark ? "#2E3A4A" : "#F3F6FB";
    QByteArray bytes = svgTemplate_;
    bytes.replace("__LAND__", land).replace("__STROKE__", stroke);
    renderer_ = std::make_unique<QSvgRenderer>(bytes);
}

void WorldMapWidget::setEndpoints(const QVector<GeoEndpoint>& endpoints) {
    endpoints_ = endpoints;
    update();
}

void WorldMapWidget::setHome(double lat, double lng, const QString& label) {
    homeLat_ = lat; homeLng_ = lng; homeLabel_ = label;
    update();
}

// Rect the 1009x666 map is drawn into (aspect-fit, centered).
static QRectF fitRect(const QSize& widget) {
    const double aspect = MAP_W / MAP_H;
    double w = widget.width(), h = w / aspect;
    if (h > widget.height()) { h = widget.height(); w = h * aspect; }
    const double x = (widget.width() - w) / 2.0;
    const double y = (widget.height() - h) / 2.0;
    return QRectF(x, y, w, h);
}

QPointF WorldMapWidget::project(double lat, double lng) const {
    const QRectF r = fitRect(size());
    const double nx = (lng - GEO_W) / (GEO_E - GEO_W);
    const double ny = (kMercTop - mercY(lat)) / (kMercTop - kMercBot);
    return QPointF(r.left() + nx * r.width(), r.top() + ny * r.height());
}

void WorldMapWidget::resizeEvent(QResizeEvent*) {
    mapCache_ = QPixmap();
}

void WorldMapWidget::rebuildMapPixmap() {
    if (!renderer_ || !renderer_->isValid()) return;
    const QRectF r = fitRect(size());
    const qreal dpr = devicePixelRatioF();
    mapCache_ = QPixmap(QSize(qRound(r.width() * dpr), qRound(r.height() * dpr)));
    mapCache_.setDevicePixelRatio(dpr);
    mapCache_.fill(Qt::transparent);
    QPainter p(&mapCache_);
    p.setRenderHint(QPainter::Antialiasing, true);
    renderer_->render(&p, QRectF(0, 0, r.width(), r.height()));
}

void WorldMapWidget::paintEvent(QPaintEvent*) {
    const Palette& pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    if (mapCache_.isNull()) rebuildMapPixmap();
    const QRectF r = fitRect(size());
    if (!mapCache_.isNull()) p.drawPixmap(r.topLeft(), mapCache_);

    const QPointF home = project(homeLat_, homeLng_);

    // Scale visual sizes with the map so they read well at any widget size.
    const double s = r.width() / MAP_W;

    // --- Arcs + traveling packets ---
    for (const auto& ep : endpoints_) {
        const QPointF dst = project(ep.lat, ep.lng);
        const double dist = std::hypot(dst.x() - home.x(), dst.y() - home.y());
        const QPointF ctrl((home.x() + dst.x()) / 2.0,
                           (home.y() + dst.y()) / 2.0 - dist * 0.34 - 10);

        QPainterPath path(home);
        path.quadTo(ctrl, dst);

        const QColor base = ep.flagged ? pal.error : pal.accent;

        // Soft glow underneath.
        QColor glow = base; glow.setAlphaF(0.20f);
        QPen glowPen(glow, std::max(2.0, 6.0 * s));
        glowPen.setCapStyle(Qt::RoundCap);
        p.setPen(glowPen); p.setBrush(Qt::NoBrush);
        p.drawPath(path);

        // Gradient stroke (faint at home, bright at destination).
        QLinearGradient g(home, dst);
        QColor c0 = base; c0.setAlphaF(0.15f);
        g.setColorAt(0.0, c0);
        g.setColorAt(1.0, base);
        QPen linePen(QBrush(g), std::max(1.2, 2.0 * s));
        linePen.setCapStyle(Qt::RoundCap);
        p.setPen(linePen);
        p.drawPath(path);

        // Traveling packet.
        const QPointF pk = path.pointAtPercent(phase_);
        double a = 1.0;
        if (phase_ < 0.08) a = phase_ / 0.08;
        else if (phase_ > 0.92) a = (1.0 - phase_) / 0.08;
        QColor pkc = base; pkc.setAlphaF(static_cast<float>(a));
        p.setPen(Qt::NoPen); p.setBrush(pkc);
        p.drawEllipse(pk, std::max(1.6, 2.4 * s), std::max(1.6, 2.4 * s));
    }

    // --- Destination nodes: pulsing halo + circular country flag ---
    const double pulse = phase_; // 0..1
    const int flagPx = std::max(14, static_cast<int>(std::round(22 * s)));
    for (const auto& ep : endpoints_) {
        const QPointF dst = project(ep.lat, ep.lng);
        const QColor base = ep.flagged ? pal.error : pal.accent;
        const double nodeR = std::max(3.0, 4.5 * s);

        QColor ring = base; ring.setAlphaF(static_cast<float>(0.45 * (1.0 - pulse)));
        p.setPen(Qt::NoPen); p.setBrush(ring);
        p.drawEllipse(dst, nodeR + pulse * nodeR * 2.4, nodeR + pulse * nodeR * 2.4);

        const QPixmap flag = CircleFlagProvider::instance().flag(ep.iso, flagPx, devicePixelRatioF());
        if (!flag.isNull()) {
            // Accent/red rim so flagged endpoints stand out.
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(base, std::max(1.2, 1.6 * s)));
            p.drawEllipse(dst, flagPx / 2.0 + 1.2, flagPx / 2.0 + 1.2);
            p.drawPixmap(QPointF(dst.x() - flagPx / 2.0, dst.y() - flagPx / 2.0), flag);
        } else {
            p.setBrush(base);
            p.setPen(QPen(pal.card, std::max(1.0, 1.4 * s)));
            p.drawEllipse(dst, nodeR, nodeR);
        }
    }

    // --- Home marker ---
    const double homeR = std::max(4.0, 6.0 * s);
    QColor hg = pal.accent; hg.setAlphaF(static_cast<float>(0.40 * (1.0 - pulse)));
    p.setPen(Qt::NoPen); p.setBrush(hg);
    p.drawEllipse(home, homeR + pulse * homeR * 2.0, homeR + pulse * homeR * 2.0);
    p.setBrush(pal.accent);
    p.setPen(QPen(pal.card, std::max(1.4, 2.2 * s)));
    p.drawEllipse(home, homeR, homeR);
    p.setPen(Qt::NoPen); p.setBrush(pal.card);
    p.drawEllipse(home, homeR * 0.34, homeR * 0.34);
}

} // namespace netmon::ui
