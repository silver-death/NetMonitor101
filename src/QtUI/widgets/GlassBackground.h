#pragma once

#include <QPixmap>
#include <QWidget>

namespace netmon::ui {

// The content-area backdrop for the glass look: paints the base canvas plus
// a few soft color "blobs" so the translucent cards layered on top have
// something luminous to filter. The blobs are rendered once into a cached
// pixmap and only re-rendered on resize or theme change, so per-frame
// repaints (page switches, scrolling) stay cheap.
class GlassBackground : public QWidget {
    Q_OBJECT
public:
    explicit GlassBackground(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void rebuildCache();

    QPixmap cache_;
};

} // namespace netmon::ui
