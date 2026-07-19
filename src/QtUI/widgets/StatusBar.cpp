#include "QtUI/widgets/StatusBar.h"

#include "QtUI/theme/ThemeManager.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QStyleOption>
#include <QTimer>

#include <QtMath>

namespace netmon::ui {

StatusBar::StatusBar(QWidget* parent) : QWidget(parent) {
    setObjectName("StatusBar");
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(30);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(28, 0, 16, 0);
    layout->setSpacing(8);

    leftLabel_ = new QLabel(this);
    leftLabel_->setObjectName("StatusText");
    rightLabel_ = new QLabel(this);
    rightLabel_->setObjectName("StatusText");

    layout->addWidget(leftLabel_);
    layout->addStretch(1);
    layout->addWidget(rightLabel_);

    // Slow breathing glow behind the dot while monitoring is active.
    pulseTimer_ = new QTimer(this);
    pulseTimer_->setInterval(50);
    connect(pulseTimer_, &QTimer::timeout, this, [this] {
        pulsePhase_ += 0.085; // full breath roughly every 3.7 s
        update();
    });

    setState(State::Idle, "Ready");
}

void StatusBar::setState(State state, const QString& message) {
    state_ = state;
    leftLabel_->setText(message);
    if (state == State::Active) {
        if (!pulseTimer_->isActive()) pulseTimer_->start();
    } else {
        pulseTimer_->stop();
    }
    update();
}

void StatusBar::setRightText(const QString& text) {
    rightLabel_->setText(text);
}

void StatusBar::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);

    // Stylesheet background first, then the status dot on top.
    QStyleOption opt;
    opt.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &painter, this);

    painter.setRenderHint(QPainter::Antialiasing, true);

    QColor dot;
    switch (state_) {
        case State::Idle:    dot = p.textMuted; break;
        case State::Active:  dot = p.success;   break;
        case State::Warning: dot = p.warning;   break;
        case State::Error:   dot = p.error;     break;
    }

    // Status dot to the left of the message, with a breathing halo while
    // active (soft radial glow whose strength follows a slow sine wave).
    const QPointF center(14, height() / 2.0);
    painter.setPen(Qt::NoPen);

    if (state_ == State::Active) {
        const qreal breath = 0.5 + 0.5 * qSin(pulsePhase_); // 0..1
        QColor halo = dot;
        halo.setAlphaF(0.10 + 0.30 * breath);
        QRadialGradient rg(center, 10.0);
        rg.setColorAt(0.0, halo);
        halo.setAlphaF(0.0);
        rg.setColorAt(1.0, halo);
        painter.setBrush(rg);
        painter.drawEllipse(center, 10.0, 10.0);
    }

    painter.setBrush(dot);
    painter.drawEllipse(center, 4, 4);
}

} // namespace netmon::ui
