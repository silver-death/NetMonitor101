#pragma once

#include <QString>
#include <QVector>
#include <QWidget>

namespace netmon::ui {

// A compact segmented toggle (icon-only segments) with a sliding accent pill
// behind the active segment. Used for the dashboard view switch
// (graph / columns / globe).
class SegmentedControl : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal indicator READ indicator WRITE setIndicator)
public:
    explicit SegmentedControl(QWidget* parent = nullptr);

    void addSegment(const QString& iconName, const QString& tooltip);
    void setCurrentIndex(int index);
    int currentIndex() const noexcept { return current_; }

    qreal indicator() const noexcept { return indicator_; }
    void setIndicator(qreal pos);

signals:
    void currentChanged(int index);

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    QSize sizeHint() const override;

private:
    struct Segment { QString iconName; QString tooltip; };
    int segmentAt(int x) const;

    QVector<Segment> segments_;
    int current_ = 0;
    qreal indicator_ = 0.0; // animated segment position
    int segmentWidth_ = 44;
    int segmentHeight_ = 34;
};

} // namespace netmon::ui
