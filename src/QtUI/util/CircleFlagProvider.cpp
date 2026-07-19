#include "QtUI/util/CircleFlagProvider.h"

#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

namespace netmon::ui {

CircleFlagProvider& CircleFlagProvider::instance() {
    static CircleFlagProvider provider;
    return provider;
}

QPixmap CircleFlagProvider::flag(const QString& iso, int size, qreal dpr) {
    const QString code = iso.toLower();
    const QString key = QString("%1|%2|%3").arg(code).arg(size).arg(dpr);
    if (auto it = cache_.constFind(key); it != cache_.constEnd()) {
        return it.value();
    }

    QPixmap pm;
    const QString path = QString(":/circle-flags/%1.svg").arg(code);
    if (QFile::exists(path)) {
        pm = QPixmap(QSize(size, size) * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QSvgRenderer renderer(path);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        renderer.render(&p, QRectF(0, 0, size, size));
    }
    cache_.insert(key, pm); // cache misses too (null) to avoid re-checking
    return pm;
}

} // namespace netmon::ui
