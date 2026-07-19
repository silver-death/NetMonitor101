#pragma once

#include <QAbstractButton>

namespace netmon::ui {

// A modern iOS-style toggle switch. Paints an optional text label on the left
// and an animated pill track + sliding knob on the right. Being a checkable
// QAbstractButton, it emits toggled(bool) exactly like a QCheckBox, so it is a
// drop-in replacement for settings rows.
class ToggleSwitch : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(qreal position READ position WRITE setPosition)

public:
    explicit ToggleSwitch(const QString& text = QString(), QWidget* parent = nullptr);

    QSize sizeHint() const override;

    qreal position() const { return position_; }
    void setPosition(qreal v);

protected:
    void paintEvent(QPaintEvent*) override;
    void enterEvent(QEnterEvent*) override;
    void leaveEvent(QEvent*) override;

private:
    void animateTo(qreal to);

    qreal position_ = 0.0; // knob travel, 0 (off) .. 1 (on)
    qreal hover_ = 0.0;
};

} // namespace netmon::ui
