#pragma once

#include <QHash>
#include <QPixmap>
#include <QSize>
#include <QString>

namespace netmon::ui {

// Renders circular country flags (HatScripts/circle-flags) by ISO alpha-2
// code. Cached by (iso, size, dpr). Unknown codes return a null pixmap so
// callers can fall back to a generic marker.
class CircleFlagProvider {
public:
    static CircleFlagProvider& instance();

    QPixmap flag(const QString& iso, int size = 18, qreal dpr = 1.0);

private:
    CircleFlagProvider() = default;
    QHash<QString, QPixmap> cache_;
};

} // namespace netmon::ui
