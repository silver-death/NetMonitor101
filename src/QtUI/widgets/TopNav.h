#pragma once

#include <QVector>
#include <QWidget>

class QHBoxLayout;

namespace netmon::ui {

class TopTabButton;

// Horizontal top navigation rail (GlassWire-style): a centered row of tabs
// that drive the main page stack, with single-selection semantics.
class TopNav : public QWidget {
    Q_OBJECT
public:
    explicit TopNav(QWidget* parent = nullptr);

    void addTab(const QString& iconName, const QString& label, int pageIndex);
    void setCurrentIndex(int pageIndex);

signals:
    void pageSelected(int pageIndex);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QHBoxLayout* layout_ = nullptr;
    QVector<TopTabButton*> tabs_;
};

} // namespace netmon::ui
