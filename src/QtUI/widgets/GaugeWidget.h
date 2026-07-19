#pragma once

#include <QString>
#include <QWidget>

namespace netmon::ui {

// A semicircular arc gauge with a large centered value and caption. The arc
// fills proportionally to value/scaleMax, animating smoothly toward new
// values. Used for the dashboard's headline total.
class GaugeWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal fraction READ fraction WRITE setFraction)
public:
    explicit GaugeWidget(QWidget* parent = nullptr);

    void setValue(qint64 value, qint64 scaleMax);
    void setCaption(const QString& caption);

    qreal fraction() const noexcept { return fraction_; }
    void setFraction(qreal f);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal fraction_ = 0.0; // animated 0..1 fill
    qint64 value_ = 0;
    QString caption_ = "TOTAL";
};

} // namespace netmon::ui
