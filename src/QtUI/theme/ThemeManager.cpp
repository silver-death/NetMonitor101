#include "QtUI/theme/ThemeManager.h"

namespace netmon::ui {

namespace {

// QColor -> "rgba(r, g, b, a)" for use in Qt style sheets (keeps alpha).
QString rgba(const QColor& c) {
    return QString("rgba(%1, %2, %3, %4)")
        .arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha());
}

} // namespace

ThemeManager& ThemeManager::instance() {
    static ThemeManager manager;
    return manager;
}

ThemeManager::ThemeManager(QObject* parent) : QObject(parent) {
    palette_ = MakeLightPalette(); // light is the default look
}

void ThemeManager::setAccent(const QColor& accent) {
    palette_.primary = accent;
    palette_.accent = accent;
    palette_.accentSoft = QColor(accent.red(), accent.green(), accent.blue(), 34);
    palette_.rowHover = QColor(accent.red(), accent.green(), accent.blue(), 24);
    palette_.info = accent;
    emit themeChanged();
}

void ThemeManager::setPalette(const Palette& palette) {
    palette_ = palette;
    emit themeChanged();
}

void ThemeManager::setDarkMode(bool dark) {
    if (dark == darkMode_) return;
    darkMode_ = dark;
    const QColor accent = palette_.accent;
    palette_ = dark ? MakeDarkPalette() : MakeLightPalette();
    setAccent(accent); // re-apply accent (also emits themeChanged)
}

QColor ThemeManager::categoryColor(int index) const {
    // A balanced, high-legibility set for magnitude bars on dark charcoal.
    static const QColor colors[] = {
        QColor("#2DD4BF"), // teal
        QColor("#60A5FA"), // blue
        QColor("#A78BFA"), // violet
        QColor("#FBBF24"), // amber
        QColor("#F472B6"), // pink
        QColor("#34D399"), // emerald
        QColor("#22D3EE"), // cyan
        QColor("#FB923C"), // orange
    };
    constexpr int count = sizeof(colors) / sizeof(colors[0]);
    return colors[((index % count) + count) % count];
}

QVector<AccentPreset> ThemeManager::accentPresets() const {
    return {
        {"Blue",   QColor("#3D7EFF")},
        {"Teal",   QColor("#2DD4BF")},
        {"Violet", QColor("#8B5CF6")},
        {"Emerald",QColor("#10B981")},
        {"Amber",  QColor("#F59E0B")},
        {"Rose",   QColor("#F43F5E")},
    };
}

QString ThemeManager::styleSheet() const {
    const Palette& p = palette_;

    // One centralized stylesheet. Widgets opt into a look via objectName or
    // dynamic properties rather than embedding their own colors.
    return QString(R"(
* {
    font-family: "Segoe UI Variable Text", "Segoe UI Variable", "Inter",
                 "Segoe UI", sans-serif;
    font-size: 13px;
    color: %TEXT%;
    outline: none;
}

QWidget#RootWindow {
    background-color: transparent;
    border: 1px solid %BORDER%;
    border-radius: %R_LARGE%px;
}

/* ---- Title bar ---- */
QWidget#TitleBar { background-color: %SURFACE%; }
QLabel#AppTitle { color: %TEXT%; font-size: 13px; font-weight: 600; }

/* ---- Top navigation ---- */
QWidget#TopNav { background-color: %SURFACE%; }

/* ---- Sidebar ---- */
QWidget#Sidebar { background-color: %SURFACE%; border-right: 1px solid %BORDER%; }
QLabel#SidebarSection {
    color: %MUTED%; font-size: 11px; font-weight: 700;
    letter-spacing: 1px; padding: 4px 16px;
}

/* ---- Content ---- */
QWidget#ContentArea { background-color: %WINDOW%; }
QLabel#PageTitle { font-size: 24px; font-weight: 700; color: %TEXT%; }
QLabel#PageSubtitle { font-size: 13px; color: %SECONDARY%; }

/* ---- Cards ---- */
QFrame#Card {
    background-color: %CARD%;
    border: 1px solid %BORDER%;
    border-radius: %R_MEDIUM%px;
}
QLabel#CardTitle { font-size: 13px; font-weight: 600; color: %TEXT%; }
QLabel#CardCaption { font-size: 12px; color: %SECONDARY%; }
QLabel#CardMetric { font-size: 30px; font-weight: 700; color: %TEXT%; }

/* ---- Status bar ---- */
QWidget#StatusBar { background-color: %SURFACE%; border-top: 1px solid %BORDER%; }
QLabel#StatusText { color: %SECONDARY%; font-size: 12px; }

/* ---- Inputs (translucent glass) ---- */
QLineEdit {
    background-color: %CARD%;
    border: 1px solid %BORDER_STRONG%;
    border-radius: %R_SMALL%px;
    padding: 7px 11px;
    color: %TEXT%;
    selection-background-color: %ACCENT%;
    selection-color: %ON_ACCENT%;
}
QLineEdit:hover { border-color: %SECONDARY%; }
QLineEdit:focus { border: 1px solid %ACCENT%; background-color: %CARD_HOVER%; }

/* ---- Search box ---- */
QLineEdit#SearchBox {
    background-color: %CARD%;
    border: 1px solid %BORDER_STRONG%;
    border-radius: %R_SMALL%px;
    padding: 7px 11px 7px 30px;
    color: %TEXT%;
    selection-background-color: %ACCENT%;
    selection-color: %ON_ACCENT%;
}
QLineEdit#SearchBox:hover { border-color: %SECONDARY%; }
QLineEdit#SearchBox:focus { border: 1px solid %ACCENT%; background-color: %CARD_HOVER%; }

/* ---- Generic push buttons (frosted pill) ---- */
QPushButton {
    background-color: %CARD%;
    border: 1px solid %BORDER_STRONG%;
    border-radius: %R_SMALL%px;
    padding: 8px 18px;
    color: %TEXT%;
    font-weight: 600;
}
QPushButton:hover { background-color: %CARD_HOVER%; border-color: %ACCENT%; color: %TEXT%; }
QPushButton:pressed { background-color: %ACCENT_SOFT%; }
QPushButton:focus { border: 1px solid %ACCENT%; }
QPushButton:checked {
    background-color: %ACCENT_SOFT%;
    border: 1px solid %ACCENT%;
    color: %ACCENT%;
    font-weight: 700;
}
QPushButton#Primary {
    background-color: %ACCENT%;
    border: 1px solid %ACCENT%;
    color: %ON_ACCENT%;
    font-weight: 700;
    padding: 8px 20px;
}
QPushButton#Primary:hover { background-color: %ACCENT_SOFT%; color: %ACCENT%; }
QPushButton#Primary:pressed { background-color: %ACCENT%; color: %ON_ACCENT%; }
QPushButton#Chip {
    border-radius: 17px;
    padding: 7px 18px;
    background-color: %CARD%;
    border: 1px solid %BORDER_STRONG%;
}
QPushButton#Chip:hover { border-color: %ACCENT%; background-color: %CARD_HOVER%; }
QPushButton#Chip:checked {
    background-color: %ACCENT_SOFT%; border-color: %ACCENT%; color: %ACCENT%;
}

/* ---- Tables ---- */
QTableView {
    background-color: transparent;
    border: none;
    gridline-color: transparent;
    selection-background-color: transparent;
    selection-color: %TEXT%;
}
QHeaderView::section {
    background-color: transparent;
    color: %MUTED%;
    border: none;
    border-bottom: 1px solid %BORDER%;
    padding: 8px 10px;
    font-weight: 600;
}
QTableView::item { border: none; padding: 0px; }

/* ---- Scrollbars ---- */
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical {
    background: %BORDER_STRONG%; border-radius: 5px; min-height: 30px;
}
QScrollBar::handle:vertical:hover { background: %SECONDARY%; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal {
    background: %BORDER_STRONG%; border-radius: 5px; min-width: 30px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }

/* ---- Checkboxes (settings toggles) ---- */
QCheckBox { color: %TEXT%; spacing: 10px; font-size: 13px; }
QCheckBox::indicator {
    width: 20px; height: 20px; border-radius: 6px;
    border: 1px solid %BORDER_STRONG%; background: %WINDOW%;
}
QCheckBox::indicator:hover { border-color: %ACCENT%; }
QCheckBox::indicator:focus { border-color: %ACCENT%; }
QCheckBox::indicator:checked { background: %ACCENT%; border-color: %ACCENT%; }

/* ---- Dashboard bits ---- */
QFrame#VDivider { background-color: %BORDER%; border: none; }
QLabel#SummaryValue { font-size: 16px; font-weight: 700; color: %TEXT%; }
QLabel#SummaryCaption {
    font-size: 11px; font-weight: 700; color: %MUTED%; letter-spacing: 1px;
}
QLabel#KpiValue { font-size: 32px; font-weight: 800; color: %TEXT%; }

/* ---- Popup menus (dropdowns) ---- */
QMenu {
    background-color: %ELEVATED%;
    border: 1px solid %BORDER_STRONG%;
    border-radius: %R_MEDIUM%px;
    padding: 6px;
}
QMenu::item {
    background: transparent;
    color: %TEXT%;
    padding: 8px 26px 8px 14px;
    border-radius: %R_SMALL%px;
    margin: 1px 2px;
}
QMenu::item:selected { background-color: %ACCENT_SOFT%; color: %TEXT%; }
QMenu::item:checked { color: %ACCENT%; font-weight: 600; }
QMenu::separator {
    height: 1px;
    background: %BORDER%;
    margin: 6px 10px;
}
QMenu::indicator { width: 0px; height: 0px; }

QToolTip {
    background-color: %ELEVATED%;
    color: %TEXT%;
    border: 1px solid %BORDER_STRONG%;
    border-radius: %R_SMALL%px;
    padding: 4px 8px;
}
)")
        .replace("%WINDOW%", rgba(p.windowBackground))
        .replace("%SURFACE%", rgba(p.surface))
        .replace("%CARD_HOVER%", rgba(p.cardHover))
        .replace("%CARD%", rgba(p.card))
        .replace("%ELEVATED%", rgba(p.elevated))
        .replace("%ACCENT_SOFT%", rgba(p.accentSoft))
        .replace("%ACCENT%", rgba(p.accent))
        .replace("%ON_ACCENT%", rgba(p.textOnAccent))
        .replace("%TEXT%", rgba(p.textPrimary))
        .replace("%SECONDARY%", rgba(p.textSecondary))
        .replace("%MUTED%", rgba(p.textMuted))
        .replace("%BORDER_STRONG%", rgba(p.borderStrong))
        .replace("%BORDER%", rgba(p.border))
        .replace("%R_SMALL%", QString::number(p.radiusSmall))
        .replace("%R_MEDIUM%", QString::number(p.radiusMedium))
        .replace("%R_LARGE%", QString::number(p.radiusLarge));
}

} // namespace netmon::ui
