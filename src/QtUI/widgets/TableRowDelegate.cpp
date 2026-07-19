#include "QtUI/widgets/TableRowDelegate.h"

#include "QtUI/theme/ThemeManager.h"

#include <QPainter>
#include <QPainterPath>

namespace netmon::ui {

TableRowDelegate::TableRowDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

void TableRowDelegate::setHoveredRow(int row) {
    hoveredRow_ = row;
}

QSize TableRowDelegate::sizeHint(const QStyleOptionViewItem& option,
                                 const QModelIndex& index) const {
    QSize s = QStyledItemDelegate::sizeHint(option, index);
    s.setHeight(38);
    return s;
}

void TableRowDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                             const QModelIndex& index) const {
    const Palette& p = ThemeManager::instance().palette();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = index.row() == hoveredRow_;

    // Row background. Rounding only the outer edges of the first/last column
    // makes the whole row look like one rounded pill.
    QColor bg(Qt::transparent);
    if (selected)      bg = p.accentSoft;
    else if (hovered)  bg = p.rowHover;
    else if (index.row() % 2) bg = p.rowOdd;

    if (bg.alpha() > 0) {
        QRectF r = option.rect;
        const int radius = p.radiusSmall;
        // Expand slightly so adjacent columns' fills meet seamlessly.
        QRectF fill = r.adjusted(0, 3, 0, -3);
        QPainterPath path;
        const bool firstCol = index.column() == 0;
        const bool lastCol = index.column() == index.model()->columnCount() - 1;
        if (firstCol || lastCol) {
            path.addRoundedRect(fill, radius, radius);
            // Square off the inner side by overpainting a rect.
            QRectF square = fill;
            if (firstCol) square.setLeft(fill.left() + radius);
            if (lastCol) square.setRight(fill.right() - radius);
            path.addRect(square);
            path.setFillRule(Qt::WindingFill);
        } else {
            path.addRect(fill);
        }
        painter->fillPath(path.simplified(), bg);
    }

    // Accent left marker on selected rows.
    if (selected && index.column() == 0) {
        QRectF marker(option.rect.left(), option.rect.top() + 8, 3, option.rect.height() - 16);
        painter->fillRect(marker, p.accent);
    }

    // Text.
    const QString text = index.data(Qt::DisplayRole).toString();
    QColor fg = p.textPrimary;
    const QVariant fgRole = index.data(Qt::ForegroundRole);
    if (fgRole.isValid()) fg = fgRole.value<QColor>();
    else if (index.column() > 0) fg = p.textSecondary;

    painter->setPen(fg);
    QFont font = option.font;
    if (index.column() == 0) font.setWeight(QFont::DemiBold);
    painter->setFont(font);

    const int pad = 12;
    QRect textRect = option.rect.adjusted(pad, 0, -pad, 0);

    // Optional leading icon (DecorationRole), e.g. real app icons.
    const QVariant decoration = index.data(Qt::DecorationRole);
    if (decoration.canConvert<QPixmap>()) {
        const QPixmap pm = decoration.value<QPixmap>();
        if (!pm.isNull()) {
            const int ih = static_cast<int>(pm.height() / pm.devicePixelRatio());
            painter->drawPixmap(textRect.left(),
                                option.rect.center().y() - ih / 2, pm);
        }
        textRect.setLeft(textRect.left() + 26);
    }
    const auto align = static_cast<Qt::Alignment>(
        index.data(Qt::TextAlignmentRole).isValid()
            ? index.data(Qt::TextAlignmentRole).toInt()
            : (Qt::AlignVCenter | Qt::AlignLeft));
    painter->drawText(textRect, align,
                      painter->fontMetrics().elidedText(text, Qt::ElideRight, textRect.width()));

    painter->restore();
}

} // namespace netmon::ui
