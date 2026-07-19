#pragma once

#include <QString>
#include <QWidget>

class QLabel;
class QTimer;

namespace netmon::ui {

// Slim bottom status strip. Shows a connection-status dot + message on the
// left and free-form stats on the right (e.g. live counts).
class StatusBar : public QWidget {
    Q_OBJECT
public:
    explicit StatusBar(QWidget* parent = nullptr);

    enum class State { Idle, Active, Warning, Error };

    void setState(State state, const QString& message);
    void setRightText(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QLabel* leftLabel_ = nullptr;
    QLabel* rightLabel_ = nullptr;
    State state_ = State::Idle;
    QTimer* pulseTimer_ = nullptr;
    qreal pulsePhase_ = 0.0; // radians, drives the breathing glow
};

} // namespace netmon::ui
