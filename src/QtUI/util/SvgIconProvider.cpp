#include "QtUI/util/SvgIconProvider.h"

#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

namespace netmon::ui {

SvgIconProvider& SvgIconProvider::instance() {
    static SvgIconProvider provider;
    return provider;
}

QByteArray SvgIconProvider::loadRecolored(const QString& name, const QColor& color) const {
    QFile file(QString(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QByteArray data = file.readAll();
    // Icons are authored with "currentColor"; swap in the concrete color.
    data.replace("currentColor", color.name(QColor::HexRgb).toUtf8());
    return data;
}

QPixmap SvgIconProvider::pixmap(const QString& name, const QColor& color, QSize size, qreal dpr) {
    const QString key = QString("%1|%2|%3x%4|%5")
        .arg(name, color.name(QColor::HexArgb))
        .arg(size.width()).arg(size.height()).arg(dpr);

    if (auto it = cache_.constFind(key); it != cache_.constEnd()) {
        return it.value();
    }

    QPixmap pm(size * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    const QByteArray svg = loadRecolored(name, color);
    if (!svg.isEmpty()) {
        QSvgRenderer renderer(svg);
        QPainter painter(&pm);
        painter.setRenderHint(QPainter::Antialiasing, true);
        renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(size)));
    }

    cache_.insert(key, pm);
    return pm;
}

QIcon SvgIconProvider::icon(const QString& name, const QColor& color, QSize size) {
    // Render at 2x and tag the pixmap's device pixel ratio so the QIcon stays
    // crisp on high-DPI displays (Windows scaling at 125-200%). A 1x pixmap
    // here renders visibly soft on button icons.
    return QIcon(pixmap(name, color, size, 2.0));
}

void SvgIconProvider::clearCache() {
    cache_.clear();
}

} // namespace netmon::ui
