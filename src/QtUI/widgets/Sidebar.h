#pragma once

#include <QVector>
#include <QWidget>

class QVBoxLayout;

namespace netmon::ui {

class NavButton;

// Left navigation rail. Holds the app's page entries and enforces
// single-selection, emitting pageSelected when the user picks one.
class Sidebar : public QWidget {
    Q_OBJECT
public:
    explicit Sidebar(QWidget* parent = nullptr);

    // Adds a nav entry bound to the given stacked-page index.
    void addItem(const QString& iconName, const QString& label, int pageIndex);
    void addSection(const QString& title);
    void setCurrentIndex(int pageIndex);

signals:
    void pageSelected(int pageIndex);

private:
    QVBoxLayout* layout_ = nullptr;
    QVector<NavButton*> buttons_;
};

} // namespace netmon::ui
