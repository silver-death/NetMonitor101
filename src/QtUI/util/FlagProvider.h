#pragma once

#include <QHash>
#include <QPixmap>
#include <QSize>
#include <QString>

namespace netmon::ui {

// Renders full-color flag / location SVGs from the resource system (unlike
// SvgIconProvider these are multi-color and are not recolored). Cached by
// (code, size, dpr). Missing codes return a null pixmap.
class FlagProvider {
public:
    static FlagProvider& instance();

    QPixmap pixmap(const QString& code, QSize size = QSize(20, 14), qreal dpr = 1.0);

private:
    FlagProvider() = default;

    QHash<QString, QPixmap> cache_;
};

} // namespace netmon::ui
