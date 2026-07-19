#pragma once

#include <QWidget>

class QLabel;

namespace netmon::ui {

class IconButton;

// Custom window title bar for the frameless main window: app logo + name on
// the left, a settings shortcut and the minimize/maximize/close controls on
// the right. Dragging the bar moves the window; double-click toggles
// maximize. The bar operates on its top-level window().
class TitleBar : public QWidget {
    Q_OBJECT
public:
    explicit TitleBar(QWidget* parent = nullptr);

    void setTitle(const QString& title);

signals:
    void settingsRequested();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void toggleMaximize();
    void refreshMaximizeIcon();

    QLabel* logoLabel_ = nullptr;
    QLabel* titleLabel_ = nullptr;
    IconButton* settingsButton_ = nullptr;
    IconButton* minButton_ = nullptr;
    IconButton* maxButton_ = nullptr;
    IconButton* closeButton_ = nullptr;

    bool dragging_ = false;
    QPoint dragStartPos_;      // cursor pos in global coords at press
    QPoint windowStartPos_;    // window top-left at press
};

} // namespace netmon::ui
