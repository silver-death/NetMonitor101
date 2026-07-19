#pragma once

#include <QColor>
#include <QHash>
#include <QIcon>
#include <QPixmap>
#include <QSize>
#include <QString>

namespace netmon::ui {

// Loads monochrome SVG icons from the Qt resource system and recolors them
// to an arbitrary color at render time. Icons in resources use the literal
// token "currentColor" for their fill/stroke; this provider substitutes the
// requested color before rasterizing, so the same asset renders in any
// theme color (primary text, muted, accent, status...).
//
// Rendered pixmaps are cached by (name,color,size,dpr) so repeated lookups
// during painting are cheap.
class SvgIconProvider {
public:
    static SvgIconProvider& instance();

    // High-DPI aware pixmap. devicePixelRatio is baked in so callers can set
    // it directly on a QLabel/paint at logical size.
    QPixmap pixmap(const QString& name, const QColor& color, QSize size, qreal dpr = 1.0);

    // Convenience: a QIcon whose normal state is drawn in `color`.
    QIcon icon(const QString& name, const QColor& color, QSize size = QSize(20, 20));

    void clearCache();

private:
    SvgIconProvider() = default;

    QByteArray loadRecolored(const QString& name, const QColor& color) const;

    QHash<QString, QPixmap> cache_;
};

} // namespace netmon::ui
