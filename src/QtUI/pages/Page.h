#pragma once

#include <QString>
#include <QWidget>

class QVBoxLayout;
class QHBoxLayout;

namespace netmon::ui {

// Base for all main-area pages. Provides the standard page header
// (title + subtitle) and a content layout below it, so every page shares
// consistent margins and typography.
class Page : public QWidget {
    Q_OBJECT
public:
    explicit Page(const QString& title, const QString& subtitle, QWidget* parent = nullptr);

    QVBoxLayout* contentLayout() const noexcept { return contentLayout_; }

    // Optional header accessory (e.g. a search box) shown to the right of
    // the title. Takes ownership.
    void setHeaderWidget(QWidget* widget);

private:
    QVBoxLayout* rootLayout_ = nullptr;
    QVBoxLayout* contentLayout_ = nullptr;
    QHBoxLayout* headerLayout_ = nullptr;
};

} // namespace netmon::ui
