#pragma once

#include <QFrame>
#include <QString>

class QVBoxLayout;
class QLabel;

namespace netmon::ui {

// A rounded surface with a soft drop shadow and a standard header
// (title + optional caption) above a content area. All dashboard panels are
// built from this so spacing, radius, and elevation stay consistent.
class Card : public QFrame {
    Q_OBJECT
public:
    explicit Card(QWidget* parent = nullptr);
    Card(const QString& title, const QString& caption, QWidget* parent = nullptr);

    void setTitle(const QString& title);
    void setCaption(const QString& caption);

    // Adds a widget to the card body; the card takes ownership.
    void addBodyWidget(QWidget* widget, int stretch = 0);
    QVBoxLayout* bodyLayout() const noexcept { return bodyLayout_; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void buildUi();

    QLabel* titleLabel_ = nullptr;
    QLabel* captionLabel_ = nullptr;
    QVBoxLayout* bodyLayout_ = nullptr;
};

} // namespace netmon::ui
