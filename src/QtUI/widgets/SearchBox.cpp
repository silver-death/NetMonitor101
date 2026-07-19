#include "QtUI/widgets/SearchBox.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"

#include <QAction>

namespace netmon::ui {

SearchBox::SearchBox(const QString& placeholder, QWidget* parent) : QLineEdit(parent) {
    setObjectName("SearchBox");
    setPlaceholderText(placeholder);
    setClearButtonEnabled(true);
    setMinimumWidth(220);
    setFixedHeight(34);

    // Leading search glyph, recolored with the theme.
    iconAction_ = addAction(
        SvgIconProvider::instance().icon(
            "search", ThemeManager::instance().palette().textMuted, QSize(16, 16)),
        QLineEdit::LeadingPosition);

    connect(&ThemeManager::instance(), &ThemeManager::themeChanged,
            this, &SearchBox::refreshIcon);
}

void SearchBox::refreshIcon() {
    const auto& p = ThemeManager::instance().palette();
    if (iconAction_) {
        iconAction_->setIcon(
            SvgIconProvider::instance().icon("search", p.textMuted, QSize(16, 16)));
    }
}

} // namespace netmon::ui
