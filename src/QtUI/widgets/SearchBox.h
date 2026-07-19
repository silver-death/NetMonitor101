#pragma once

#include <QLineEdit>

class QAction;

namespace netmon::ui {

// A styled search field with a leading themed magnifier icon. Emits the live
// text so pages can filter as the user types.
class SearchBox : public QLineEdit {
    Q_OBJECT
public:
    explicit SearchBox(const QString& placeholder = "Search...", QWidget* parent = nullptr);

private:
    void refreshIcon();

    QAction* iconAction_ = nullptr;
};

} // namespace netmon::ui
