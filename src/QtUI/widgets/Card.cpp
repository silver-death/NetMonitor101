#include "QtUI/widgets/Card.h"

#include "QtUI/theme/ThemeManager.h"

#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

namespace netmon::ui {

Card::Card(QWidget* parent) : QFrame(parent) {
    buildUi();
}

Card::Card(const QString& title, const QString& caption, QWidget* parent) : QFrame(parent) {
    buildUi();
    setTitle(title);
    setCaption(caption);
}

void Card::buildUi() {
    setObjectName("Card");
    // objectName drives the stylesheet (background, border, radius).

    // Soft, diffuse shadow that reads well on both light and dark canvases.
    auto* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(34);
    shadow->setXOffset(0);
    shadow->setYOffset(8);
    shadow->setColor(QColor(30, 45, 80, 40));
    setGraphicsEffect(shadow);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(4);

    titleLabel_ = new QLabel(this);
    titleLabel_->setObjectName("CardTitle");
    root->addWidget(titleLabel_);

    captionLabel_ = new QLabel(this);
    captionLabel_->setObjectName("CardCaption");
    captionLabel_->setVisible(false);
    root->addWidget(captionLabel_);

    bodyLayout_ = new QVBoxLayout();
    bodyLayout_->setContentsMargins(0, 10, 0, 0);
    bodyLayout_->setSpacing(8);
    root->addLayout(bodyLayout_, 1);
}

void Card::paintEvent(QPaintEvent* event) {
    // Stylesheet-driven background + hairline border first.
    QFrame::paintEvent(event);

    // Glassmorphism "light reflection": a soft highlight along the top edge,
    // brightest in the middle and fading toward the corners, as if the pane
    // were lit from above. Painted as a stroked rounded path clipped to the
    // top band so it hugs the corner radius.
    const Palette& p = ThemeManager::instance().palette();
    const bool dark = ThemeManager::instance().isDarkMode();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPainterPath path;
    path.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5),
                        p.radiusMedium, p.radiusMedium);

    QColor edge(255, 255, 255, dark ? 56 : 210);
    QColor fade = edge;
    fade.setAlpha(0);
    QLinearGradient g(0, 0, width(), 0);
    g.setColorAt(0.0, fade);
    g.setColorAt(0.30, edge);
    g.setColorAt(0.70, edge);
    g.setColorAt(1.0, fade);

    painter.setClipRect(0, 0, width(), p.radiusMedium + 4);
    painter.setPen(QPen(QBrush(g), 1.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(path);
}

void Card::setTitle(const QString& title) {
    titleLabel_->setText(title);
    titleLabel_->setVisible(!title.isEmpty());
}

void Card::setCaption(const QString& caption) {
    captionLabel_->setText(caption);
    captionLabel_->setVisible(!caption.isEmpty());
}

void Card::addBodyWidget(QWidget* widget, int stretch) {
    bodyLayout_->addWidget(widget, stretch);
}

} // namespace netmon::ui
