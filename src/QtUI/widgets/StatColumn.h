#pragma once

#include "QtUI/controllers/DashboardData.h"

#include <QVector>
#include <QWidget>

namespace netmon::ui {

// One dense data column of the traffic dashboard (Apps / Hosts / Traffic
// Type / Countries-style). Renders a section title and a ranked list of
// rows, each with a colored category dot, an elided label, a right-aligned
// value, and a thin magnitude bar whose width is proportional to the row's
// share of the column maximum. Fully custom-painted.
class StatColumn : public QWidget {
    Q_OBJECT
public:
    explicit StatColumn(const QString& title, QWidget* parent = nullptr);

    void setRows(const QVector<AggRow>& rows);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    int rowAt(int y) const;

    QString title_;
    QVector<AggRow> rows_;
    qint64 maxValue_ = 0;
    int hoveredRow_ = -1;
};

} // namespace netmon::ui
