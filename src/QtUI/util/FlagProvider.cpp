#include "QtUI/util/FlagProvider.h"

#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

namespace netmon::ui {

FlagProvider& FlagProvider::instance() {
    static FlagProvider provider;
    return provider;
}

QPixmap FlagProvider::pixmap(const QString& code, QSize size, qreal dpr) {
    const QString key = QString("%1|%2x%3|%4")
        .arg(code).arg(size.width()).arg(size.height()).arg(dpr);
    if (auto it = cache_.constFind(key); it != cache_.constEnd()) {
        return it.value();
    }

    QPixmap pm(size * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    const QString path = QString(":/flags/%1.svg").arg(code);
    if (QFile::exists(path)) {
        QSvgRenderer renderer(path);
        QPainter painter(&pm);
        painter.setRenderHint(QPainter::Antialiasing, true);
        renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(size)));
    }

    cache_.insert(key, pm);
    return pm;
}

} // namespace netmon::ui
