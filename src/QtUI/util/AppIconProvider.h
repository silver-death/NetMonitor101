#pragma once

#include <QHash>
#include <QPixmap>
#include <QString>

namespace netmon::ui {

// Extracts the real application icon embedded in an executable (the same
// icon Explorer shows) via the Win32 shell API, converts it to a QPixmap,
// and caches it by path. This is what gives the Apps column real logos
// (Chrome, Firefox, ...) instead of generic markers.
//
// Returns a null pixmap if the path is empty or the icon can't be read;
// callers fall back to a colored dot.
class AppIconProvider {
public:
    static AppIconProvider& instance();

    QPixmap iconForPath(const QString& exePath, int size = 16);

    void clearCache();

private:
    AppIconProvider() = default;

    QHash<QString, QPixmap> cache_;
};

} // namespace netmon::ui
