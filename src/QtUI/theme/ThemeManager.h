#pragma once

#include "QtUI/theme/Theme.h"

#include <QObject>
#include <QString>
#include <QVector>

namespace netmon::ui {

// Central owner of the active Palette. Builds the global Qt stylesheet from
// the palette and exposes helpers so custom-painted widgets (graph, table
// delegate) can read colors directly. A single instance lives in main() and
// is reachable via ThemeManager::instance().
//
// Emitting themeChanged() lets widgets that paint themselves refresh; QSS
// styled widgets update automatically when the app stylesheet is reset.
class ThemeManager : public QObject {
    Q_OBJECT
public:
    static ThemeManager& instance();

    const Palette& palette() const noexcept { return palette_; }

    // Full generated application stylesheet for the current palette.
    QString styleSheet() const;

    QVector<AccentPreset> accentPresets() const;

    // Cycling palette for per-row/category magnitude bars (apps, hosts, ...).
    QColor categoryColor(int index) const;

    bool isDarkMode() const noexcept { return darkMode_; }

signals:
    void themeChanged();

public slots:
    void setAccent(const QColor& accent);
    void setPalette(const Palette& palette);
    // Switches between the light (default) and charcoal palettes, keeping
    // the currently selected accent.
    void setDarkMode(bool dark);

private:
    explicit ThemeManager(QObject* parent = nullptr);
    ThemeManager(const ThemeManager&) = delete;
    ThemeManager& operator=(const ThemeManager&) = delete;

    Palette palette_;
    bool darkMode_ = false;
};

} // namespace netmon::ui
