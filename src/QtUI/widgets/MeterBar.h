#pragma once

#include <QColor>
#include <QString>
#include <QWidget>

namespace netmon::ui {

// A labeled horizontal meter: caption + value on top, a thin rounded track
// with a gradient fill below, animating to new values. Used for WAN / LAN
// breakdowns in the summary strip.
class MeterBar : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal fraction READ fraction WRITE setFraction)
public:
    explicit MeterBar(const QString& label, const QColor& color, QWidget* parent = nullptr);

    void setValue(qint64 value, qint64 scaleMax);

    qreal fraction() const noexcept { return fraction_; }
    void setFraction(qreal f);

protected:
    void paintEvent(QPaintEvent* event) override;
    QSize sizeHint() const override;

private:
    QString label_;
    QColor color_;
    qint64 value_ = 0;
    qreal fraction_ = 0.0;
};

} // namespace netmon::ui
