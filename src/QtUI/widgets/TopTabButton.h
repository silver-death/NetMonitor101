#pragma once

#include <QString>
#include <QWidget>

namespace netmon::ui {

// A single top-navigation tab: icon + label laid out horizontally, with an
// animated accent pill behind the active tab and a hover fade. Selection is
// coordinated by TopNav (one active at a time).
class TopTabButton : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal hover READ hover WRITE setHover)
    Q_PROPERTY(qreal selection READ selection WRITE setSelection)
public:
    TopTabButton(QString iconName, QString label, int pageIndex, QWidget* parent = nullptr);

    int pageIndex() const noexcept { return pageIndex_; }
    void setSelected(bool selected);

    qreal hover() const noexcept { return hover_; }
    void setHover(qreal v);
    qreal selection() const noexcept { return selection_; }
    void setSelection(qreal v);

    QSize sizeHint() const override;

signals:
    void activated(int pageIndex);

protected:
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void animate(const char* prop, qreal to);

    QString iconName_;
    QString label_;
    int pageIndex_;
    bool selected_ = false;
    qreal hover_ = 0.0;
    qreal selection_ = 0.0;
};

} // namespace netmon::ui
