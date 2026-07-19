#pragma once

#include "QtUI/controllers/DashboardData.h"

#include <QVector>
#include <QWidget>
#include <memory>

class QSvgRenderer;
class QTimer;

namespace netmon::ui {

// Renders the world map (from the bundled world.svg) tinted to the current
// theme, and plots live connections as glowing arcs from a home location to
// each geolocated endpoint, with animated packets traveling along them and
// pulsing destination nodes. The map SVG uses a MapSVG geoViewBox; endpoints
// are placed with the matching Mercator projection.
class WorldMapWidget : public QWidget {
    Q_OBJECT
public:
    explicit WorldMapWidget(QWidget* parent = nullptr);
    ~WorldMapWidget() override;

    void setEndpoints(const QVector<GeoEndpoint>& endpoints);
    // Optional: override the home marker (defaults to a neutral mid-latitude).
    void setHome(double lat, double lng, const QString& label);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void rebuildMapPixmap();
    void reloadThemedSvg();
    QPointF project(double lat, double lng) const; // geo -> widget pixels

    std::unique_ptr<QSvgRenderer> renderer_;
    QByteArray svgTemplate_;   // raw SVG with a fill placeholder
    QPixmap mapCache_;         // rendered map at current size/theme
    QString cacheKey_;

    QVector<GeoEndpoint> endpoints_;
    double homeLat_ = 33.6;
    double homeLng_ = -7.6;
    QString homeLabel_ = "Your PC";

    double phase_ = 0.0;       // 0..1 animation phase for traveling packets
    QTimer* timer_ = nullptr;  // paused while the map is hidden
};

} // namespace netmon::ui
