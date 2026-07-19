#pragma once

#include <QColor>
#include <QVector>
#include <QWidget>

namespace netmon::ui {

// Reusable line-graph surface. This foundation renders placeholder series
// with a filled area, grid, and smooth curve, but deliberately contains NO
// real data logic. The public API is shaped for the features that will be
// added later:
//   - multiple named series (addSeries)
//   - live append (pushPoint) with a rolling window
//   - zoom / pan via setViewRange (wired to wheel/drag later)
//   - smooth animation via an animation phase used during repaint
//
// Colors come entirely from the theme.
class GraphWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal animationPhase READ animationPhase WRITE setAnimationPhase)
public:
    struct Series {
        QString name;
        QColor color;
        QVector<double> points; // y values; x is implicit index
        bool filled = true;
    };

    explicit GraphWidget(QWidget* parent = nullptr);

    int addSeries(const QString& name, const QColor& color, bool filled = true);
    void setSeriesData(int seriesId, const QVector<double>& points);
    void pushPoint(int seriesId, double value);   // live-update hook
    void clear();

    // Normalized value axis; auto if not set.
    void setValueRange(double min, double max);

    // View window into the x domain [0..1] for future zoom/pan.
    void setViewRange(double start, double end);

    qreal animationPhase() const noexcept { return animationPhase_; }
    void setAnimationPhase(qreal phase);

    // Fills each series with smooth placeholder data so the foundation has
    // something to show before real monitoring is wired in.
    void loadPlaceholderData(int samples = 48);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPair<double, double> effectiveRange() const;

    QVector<Series> series_;
    int maxPoints_ = 120;          // rolling window cap
    double valueMin_ = 0.0;
    double valueMax_ = 0.0;         // 0,0 => auto
    bool autoRange_ = true;
    double viewStart_ = 0.0;
    double viewEnd_ = 1.0;
    qreal animationPhase_ = 0.0;
};

} // namespace netmon::ui
