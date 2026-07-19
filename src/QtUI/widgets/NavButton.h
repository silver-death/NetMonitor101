#pragma once

#include <QString>
#include <QWidget>

namespace netmon::ui {

// A single sidebar navigation entry: SVG icon + label, with an animated
// selection pill and hover highlight. Selection state is driven by the
// Sidebar (radio-like: one active at a time).
class NavButton : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal hover READ hover WRITE setHover)
    Q_PROPERTY(qreal selection READ selection WRITE setSelection)
public:
    NavButton(QString iconName, QString label, int pageIndex, QWidget* parent = nullptr);

    int pageIndex() const noexcept { return pageIndex_; }
    void setSelected(bool selected);
    bool isSelected() const noexcept { return selected_; }

    qreal hover() const noexcept { return hover_; }
    void setHover(qreal value);
    qreal selection() const noexcept { return selection_; }
    void setSelection(qreal value);

signals:
    void activated(int pageIndex);

protected:
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void animate(const char* prop, qreal to, int ms);

    QString iconName_;
    QString label_;
    int pageIndex_;
    bool selected_ = false;
    qreal hover_ = 0.0;
    qreal selection_ = 0.0;
};

} // namespace netmon::ui
