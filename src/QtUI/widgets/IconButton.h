#pragma once

#include <QColor>
#include <QSize>
#include <QString>
#include <QWidget>

namespace netmon::ui {

// A flat, square-ish button that renders a theme-recolored SVG icon and
// animates its background on hover/press. Used for window controls and the
// toolbar. Icon color and hover background follow the theme automatically.
class IconButton : public QWidget {
    Q_OBJECT
    // Animated 0..1 highlight amount driving the hover background alpha.
    Q_PROPERTY(qreal hover READ hover WRITE setHover)
public:
    explicit IconButton(QString iconName, QWidget* parent = nullptr);

    void setIconName(QString iconName);
    void setIconSize(QSize size);
    // Overrides the themed icon color (e.g. red for a close button hover).
    void setDangerHover(bool danger);

    qreal hover() const noexcept { return hover_; }
    void setHover(qreal value);

signals:
    void clicked();

protected:
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void animateHover(qreal target);

    QString iconName_;
    QSize iconSize_{18, 18};
    bool danger_ = false;
    bool pressed_ = false;
    qreal hover_ = 0.0;
};

} // namespace netmon::ui
