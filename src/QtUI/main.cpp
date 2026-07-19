#include "QtUI/app/MainWindow.h"
#include "QtUI/theme/ThemeManager.h"

#include <QApplication>
#include <QSettings>
#include <QStyleFactory>

using namespace netmon::ui;

namespace {

// Builds a QPalette mirroring the app theme so widgets the stylesheet does
// not cover (scroll viewports, plain QWidgets) never fall back to the OS
// light/dark palette.
QPalette MakeQtPalette(const Palette& p) {
    QPalette pal;
    pal.setColor(QPalette::Window, p.windowBackground);
    pal.setColor(QPalette::Base, p.card);
    pal.setColor(QPalette::AlternateBase, p.cardHover);
    pal.setColor(QPalette::Button, p.card);
    pal.setColor(QPalette::Text, p.textPrimary);
    pal.setColor(QPalette::WindowText, p.textPrimary);
    pal.setColor(QPalette::ButtonText, p.textPrimary);
    pal.setColor(QPalette::PlaceholderText, p.textMuted);
    pal.setColor(QPalette::Highlight, p.accent);
    pal.setColor(QPalette::HighlightedText, p.textOnAccent);
    pal.setColor(QPalette::ToolTipBase, p.elevated);
    pal.setColor(QPalette::ToolTipText, p.textPrimary);
    return pal;
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("NetMonitor");
    QApplication::setOrganizationName("NetMonitor");

    // Fusion + explicit palette: never inherit the OS light/dark palette.
    QApplication::setStyle(QStyleFactory::create("Fusion"));

    auto& theme = ThemeManager::instance();
    QApplication::setPalette(MakeQtPalette(theme.palette()));
    app.setStyleSheet(theme.styleSheet());
    QObject::connect(&theme, &ThemeManager::themeChanged, &app, [&app, &theme] {
        QApplication::setPalette(MakeQtPalette(theme.palette()));
        app.setStyleSheet(theme.styleSheet());
    });

    MainWindow window;
    if (QSettings().value("behavior/startMinimized", false).toBool()) {
        window.showMinimized();
    } else {
        window.show();
    }
    return app.exec();
}
