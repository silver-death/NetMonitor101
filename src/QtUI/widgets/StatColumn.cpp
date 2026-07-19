#include "QtUI/widgets/StatColumn.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/AppIconProvider.h"
#include "QtUI/util/CircleFlagProvider.h"
#include "QtUI/util/FlagProvider.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace netmon::ui {

namespace {
constexpr int kTitleHeight = 34;
constexpr int kRowHeight = 44;
constexpr int kPadX = 4;
} // namespace

StatColumn::StatColumn(const QString& title, QWidget* parent)
    : QWidget(parent), title_(title) {
    setMouseTracking(true);
    setMinimumWidth(180);
}

void StatColumn::setRows(const QVector<AggRow>& rows) {
    const int oldCount = rows_.size();
    rows_ = rows;
    maxValue_ = 0;
    for (const auto& r : rows_) maxValue_ = std::max(maxValue_, r.value);
    if (rows_.size() != oldCount) updateGeometry();
    update();
}

QSize StatColumn::sizeHint() const {
    // Reserve space for a "full" column so the layout doesn't collapse when
    // early polls return fewer rows than later ones.
    const int rowCount = std::max(8, static_cast<int>(rows_.size()));
    return QSize(220, kTitleHeight + kRowHeight * rowCount);
}

QSize StatColumn::minimumSizeHint() const {
    // Allow shrinking to ~4 rows; anything beyond the visible area clips.
    return QSize(180, kTitleHeight + kRowHeight * 4);
}

int StatColumn::rowAt(int y) const {
    if (y < kTitleHeight) return -1;
    const int idx = (y - kTitleHeight) / kRowHeight;
    return (idx >= 0 && idx < rows_.size()) ? idx : -1;
}

void StatColumn::mouseMoveEvent(QMouseEvent* event) {
    const int row = rowAt(static_cast<int>(event->position().y()));
    if (row != hoveredRow_) {
        hoveredRow_ = row;
        update();
    }
}

void StatColumn::leaveEvent(QEvent*) {
    if (hoveredRow_ != -1) {
        hoveredRow_ = -1;
        update();
    }
}

void StatColumn::paintEvent(QPaintEvent*) {
    const Palette& p = ThemeManager::instance().palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int w = width();

    // --- Section title ---
    QFont titleFont = font();
    titleFont.setPixelSize(11);
    titleFont.setWeight(QFont::Bold);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.8);
    painter.setFont(titleFont);
    painter.setPen(p.textMuted);
    painter.drawText(QRect(kPadX, 0, w - kPadX * 2, kTitleHeight),
                     Qt::AlignVCenter | Qt::AlignLeft, title_.toUpper());

    QFont rowFont = font();
    rowFont.setPixelSize(13);
    const QFontMetrics fm(rowFont);
    QFont valueFont = rowFont;
    valueFont.setWeight(QFont::DemiBold);

    for (int i = 0; i < rows_.size(); ++i) {
        const AggRow& r = rows_[i];
        const int top = kTitleHeight + i * kRowHeight;
        const QRect rowRect(0, top, w, kRowHeight);
        const QColor color = ThemeManager::instance().categoryColor(r.colorIndex);

        // Hover highlight for the whole row.
        if (i == hoveredRow_) {
            QColor hover = p.cardHover;
            painter.setPen(Qt::NoPen);
            painter.setBrush(hover);
            painter.drawRoundedRect(rowRect.adjusted(kPadX - 2, 3, -(kPadX - 2), -3),
                                    p.radiusSmall, p.radiusSmall);
        }

        const int glyphX = kPadX + 4;
        const int textX = glyphX + 26;
        const int centerY = top + kRowHeight / 2 - 6;

        // Row glyph: real app icon > country/location flag > colored dot.
        QPixmap glyph;
        if (!r.iconPath.isEmpty()) {
            glyph = AppIconProvider::instance().iconForPath(r.iconPath, 18);
        }
        if (glyph.isNull() && !r.flagCode.isEmpty()) {
            glyph = CircleFlagProvider::instance().flag(r.flagCode, 18, devicePixelRatioF());
            if (glyph.isNull())
                glyph = FlagProvider::instance().pixmap(r.flagCode, QSize(20, 14), devicePixelRatioF());
        }
        if (!glyph.isNull()) {
            const int gw = static_cast<int>(glyph.width() / glyph.devicePixelRatio());
            const int gh = static_cast<int>(glyph.height() / glyph.devicePixelRatio());
            painter.drawPixmap(QPointF(glyphX, centerY - gh / 2.0), glyph);
            Q_UNUSED(gw);
        } else {
            painter.setPen(Qt::NoPen);
            painter.setBrush(color);
            painter.drawEllipse(QPointF(glyphX + 3, centerY), 4, 4);
        }

        // Value (right aligned).
        const QString valueText = QString::number(r.value);
        painter.setFont(valueFont);
        const int valueW = fm.horizontalAdvance(valueText) + 12;
        painter.setPen(p.textSecondary);
        painter.drawText(QRect(w - valueW - kPadX, top, valueW, kRowHeight - 12),
                         Qt::AlignVCenter | Qt::AlignRight, valueText);

        // Label (elided to leave room for the value).
        painter.setFont(rowFont);
        painter.setPen(p.textPrimary);
        const int labelW = w - textX - valueW - kPadX;
        const QString label = fm.elidedText(r.label, Qt::ElideRight, labelW);
        painter.drawText(QRect(textX, top, labelW, kRowHeight - 12),
                         Qt::AlignVCenter | Qt::AlignLeft, label);

        // Magnitude bar under the row.
        const int barY = top + kRowHeight - 13;
        const int barMaxW = w - textX - kPadX;
        const double frac = maxValue_ > 0 ? static_cast<double>(r.value) / maxValue_ : 0.0;
        const int barW = std::max(6, static_cast<int>(barMaxW * frac));

        // Track.
        QColor track = p.border;
        painter.setBrush(track);
        painter.drawRoundedRect(QRectF(textX, barY, barMaxW, 3), 1.5, 1.5);
        // Fill (gradient toward transparent tail).
        QLinearGradient g(textX, 0, textX + barW, 0);
        QColor c0 = color; c0.setAlphaF(0.95f);
        QColor c1 = color; c1.setAlphaF(0.55f);
        g.setColorAt(0.0, c0);
        g.setColorAt(1.0, c1);
        painter.setBrush(g);
        painter.drawRoundedRect(QRectF(textX, barY, barW, 3), 1.5, 1.5);
    }
}

} // namespace netmon::ui
