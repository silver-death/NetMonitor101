#include "QtUI/theme/Theme.h"

namespace netmon::ui {

Palette MakeDarkPalette() {
    return Palette{}; // struct defaults are the charcoal palette
}

Palette MakeLightPalette() {
    Palette p;
    p.name = "Light";

    // Clean, airy whites with a cool gray canvas. Cards are lightly
    // translucent so the ambient backdrop glows through (the glass look).
    p.windowBackground = QColor("#EEF1F7");
    p.surface          = QColor(255, 255, 255, 150);  // acrylic shows through
    p.card             = QColor(255, 255, 255, 165);
    p.cardHover        = QColor(255, 255, 255, 215);
    p.elevated         = QColor("#FFFFFF");

    // GlassWire-leaning vivid blue accent.
    p.primary    = QColor("#3D7EFF");
    p.accent     = QColor("#3D7EFF");
    p.accentSoft = QColor(61, 126, 255, 30);

    p.textPrimary   = QColor("#161D2A");
    p.textSecondary = QColor("#4E5A6B");
    p.textMuted     = QColor("#768290");
    p.textOnAccent  = QColor("#FFFFFF");

    // Translucent navy hairlines (glass edges) instead of solid greys.
    p.border       = QColor(30, 45, 90, 34);
    p.borderStrong = QColor(30, 45, 90, 60);

    p.success = QColor("#1FB871");
    p.warning = QColor("#F6A609");
    p.error   = QColor("#E5484D");
    p.info    = QColor("#3D7EFF");

    p.rowEven  = QColor(0, 0, 0, 0);
    p.rowOdd   = QColor(20, 40, 80, 8);
    p.rowHover = QColor(61, 126, 255, 22);

    return p;
}

} // namespace netmon::ui
