#pragma once

#include <QColor>
#include <QString>

namespace netmon::ui {

// The complete set of colors the UI is built from. Every widget reads its
// colors from here (via ThemeManager) -- there are no hardcoded color
// literals inside widgets, so swapping palette or accent restyles the whole
// app at once.
struct Palette {
    QString name = "Charcoal";

    // Surfaces, from farthest-back to nearest-front. Dark charcoal family
    // built around #1B1E24 -- deliberately not pure black, with subtle
    // tonal steps between layers.
    QColor windowBackground = QColor("#121620"); // app window base
    QColor surface          = QColor(24, 28, 36, 130);  // title bar / nav (acrylic shows through)
    QColor card             = QColor(28, 33, 43, 150);  // cards, panels (glass)
    QColor cardHover        = QColor(48, 56, 70, 190);
    QColor elevated         = QColor("#2A2F39"); // popups, menus (opaque)

    // Accent (user-switchable). A refined teal drives interactive highlights
    // and chart gradients -- a cybersecurity-leaning take, not a clone.
    QColor primary    = QColor("#2DD4BF");
    QColor accent     = QColor("#2DD4BF");
    QColor accentSoft = QColor(45, 212, 191, 34); // translucent accent wash

    // Text.
    QColor textPrimary   = QColor("#F2F4F8");
    QColor textSecondary = QColor("#A9B2C0");
    QColor textMuted     = QColor("#7C8698");
    QColor textOnAccent  = QColor("#08120F");

    // Lines & separators. Glassmorphism rule: never solid grey -- hairlines
    // are translucent white so they read as lit glass edges on any backdrop.
    QColor border       = QColor(255, 255, 255, 22);
    QColor borderStrong = QColor(255, 255, 255, 44);

    // Semantic status colors.
    QColor success = QColor("#34D399");
    QColor warning = QColor("#FBBF24");
    QColor error   = QColor("#F87171");
    QColor info    = QColor("#60A5FA");

    // Rows (tables).
    QColor rowEven  = QColor(255, 255, 255, 0);
    QColor rowOdd   = QColor(255, 255, 255, 5);
    QColor rowHover = QColor(45, 212, 191, 24);

    // Geometry tokens kept with the palette so styling stays centralized.
    int radiusSmall  = 8;
    int radiusMedium = 14; // cards
    int radiusLarge  = 18;
};

// A handful of accent presets the Settings page / ThemeManager can offer.
struct AccentPreset {
    QString name;
    QColor color;
};

// Built-in palettes. Light is the default look (clean white, GlassWire-like
// airiness); dark is the charcoal alternative. Both share geometry tokens.
Palette MakeLightPalette();
Palette MakeDarkPalette();

} // namespace netmon::ui
