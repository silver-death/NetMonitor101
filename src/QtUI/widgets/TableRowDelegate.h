#pragma once

#include <QStyledItemDelegate>

namespace netmon::ui {

// Paints table rows the "card" way: alternating row washes, a themed hover
// highlight, an accent-tinted selection, and rounded ends on the first/last
// cell of each row so a selected/hovered row reads as a single rounded pill.
// The owning DataTable feeds it the currently hovered row.
class TableRowDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit TableRowDelegate(QObject* parent = nullptr);

    void setHoveredRow(int row);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;

private:
    int hoveredRow_ = -1;
};

} // namespace netmon::ui
