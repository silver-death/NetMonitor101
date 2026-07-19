#include "QtUI/pages/SettingsPage.h"

#include "QtUI/controllers/VirusTotalScanner.h"
#include "QtUI/theme/ThemeManager.h"
#include "QtUI/widgets/Card.h"
#include "QtUI/widgets/ToggleSwitch.h"

#include <QButtonGroup>
#include <QCoreApplication>
#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>

namespace netmon::ui {

namespace {

// A settings row: caption on the left, control(s) on the right.
QHBoxLayout* row(const QString& label, QWidget* parent) {
    auto* r = new QHBoxLayout();
    r->setSpacing(10);
    auto* l = new QLabel(label, parent);
    r->addWidget(l);
    r->addStretch(1);
    return r;
}

QPushButton* makeSwatch(const QColor& color, QWidget* parent) {
    auto* b = new QPushButton(parent);
    b->setFixedSize(30, 30);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(QString(
        "QPushButton{background:%1;border-radius:15px;border:2px solid transparent;}"
        "QPushButton:hover{border:2px solid %2;}")
        .arg(color.name(), color.lighter(130).name()));
    return b;
}

} // namespace

SettingsPage::SettingsPage(QWidget* parent)
    : Page("Settings", "", parent) {
    auto& theme = ThemeManager::instance();
    QSettings s;

    // ---- Appearance ----
    auto* appearance = new Card("Appearance", "", this);
    auto* themeRow = row("Theme", appearance);
    auto* light = new QPushButton("Light", appearance);
    auto* dark = new QPushButton("Dark", appearance);
    light->setCheckable(true); dark->setCheckable(true);
    light->setChecked(!theme.isDarkMode()); dark->setChecked(theme.isDarkMode());
    auto* themeGroup = new QButtonGroup(this);
    themeGroup->addButton(light); themeGroup->addButton(dark); themeGroup->setExclusive(true);
    for (auto* b : {light, dark}) b->setCursor(Qt::PointingHandCursor);
    themeRow->addWidget(light); themeRow->addWidget(dark);
    appearance->bodyLayout()->addLayout(themeRow);
    connect(light, &QPushButton::clicked, &theme, [&theme] { theme.setDarkMode(false); });
    connect(dark, &QPushButton::clicked, &theme, [&theme] { theme.setDarkMode(true); });

    auto* accentRow = row("Accent", appearance);
    for (const AccentPreset& preset : theme.accentPresets()) {
        auto* sw = makeSwatch(preset.color, appearance);
        const QColor c = preset.color;
        connect(sw, &QPushButton::clicked, &theme, [&theme, c] { theme.setAccent(c); });
        accentRow->addWidget(sw);
    }
    appearance->bodyLayout()->addLayout(accentRow);
    appearance->bodyLayout()->addStretch(1);

    // ---- Behavior ----
    auto* behavior = new Card("Behavior", "", this);
    QSettings runKeys("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      QSettings::NativeFormat);

    auto* startup = new ToggleSwitch("Launch at Windows startup", behavior);
    startup->setChecked(runKeys.contains("NetMonitor"));
    connect(startup, &ToggleSwitch::toggled, this, [](bool on) {
        QSettings rk("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                     QSettings::NativeFormat);
        if (on) rk.setValue("NetMonitor",
                            QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
        else rk.remove("NetMonitor");
    });

    auto* toTray = new ToggleSwitch("Minimize to tray on close", behavior);
    toTray->setChecked(s.value("behavior/minimizeToTray", false).toBool());
    connect(toTray, &ToggleSwitch::toggled, this,
            [](bool on) { QSettings().setValue("behavior/minimizeToTray", on); });

    auto* notify = new ToggleSwitch("Desktop notifications", behavior);
    notify->setChecked(s.value("behavior/notifications", true).toBool());
    connect(notify, &ToggleSwitch::toggled, this,
            [](bool on) { QSettings().setValue("behavior/notifications", on); });

    auto* startMin = new ToggleSwitch("Start minimized", behavior);
    startMin->setChecked(s.value("behavior/startMinimized", false).toBool());
    connect(startMin, &ToggleSwitch::toggled, this,
            [](bool on) { QSettings().setValue("behavior/startMinimized", on); });

    behavior->bodyLayout()->addWidget(startup);
    behavior->bodyLayout()->addWidget(toTray);
    behavior->bodyLayout()->addWidget(notify);
    behavior->bodyLayout()->addWidget(startMin);
    behavior->bodyLayout()->addStretch(1);

    // ---- Monitoring ----
    auto* monitoring = new Card("Monitoring", "", this);
    auto* pollRow = row("Refresh interval", monitoring);
    auto* group = new QButtonGroup(this);
    const int saved = s.value("monitoring/intervalMs", 2000).toInt();
    const QPair<QString, int> intervals[] = {{"1s", 1000}, {"2s", 2000}, {"5s", 5000}, {"10s", 10000}};
    for (const auto& [label, ms] : intervals) {
        auto* b = new QPushButton(label, monitoring);
        b->setCheckable(true); b->setChecked(ms == saved);
        b->setCursor(Qt::PointingHandCursor);
        group->addButton(b);
        const int value = ms;
        connect(b, &QPushButton::clicked, this, [this, value] {
            QSettings().setValue("monitoring/intervalMs", value);
            emit pollIntervalChanged(value);
        });
        pollRow->addWidget(b);
    }
    group->setExclusive(true);
    monitoring->bodyLayout()->addLayout(pollRow);
    monitoring->bodyLayout()->addStretch(1);

    // ---- Integrations ----
    auto* integrations = new Card("Integrations", "", this);
    auto* vtRow = row("VirusTotal API key", integrations);
    auto* vtEdit = new QLineEdit(integrations);
    vtEdit->setEchoMode(QLineEdit::Password);
    vtEdit->setPlaceholderText("API key");
    vtEdit->setMinimumWidth(320);
    vtEdit->setText(VirusTotalScanner::storedApiKey());
    auto* vtSave = new QPushButton("Save", integrations);
    vtSave->setObjectName("Primary");
    vtSave->setCursor(Qt::PointingHandCursor);
    vtRow->addWidget(vtEdit);
    vtRow->addWidget(vtSave);
    integrations->bodyLayout()->addLayout(vtRow);
    integrations->bodyLayout()->addStretch(1);
    connect(vtSave, &QPushButton::clicked, this, [vtEdit, vtSave] {
        VirusTotalScanner::storeApiKey(vtEdit->text());
        vtSave->setText("Saved");
        QTimer::singleShot(1400, vtSave, [vtSave] { vtSave->setText("Save"); });
    });

    contentLayout()->addWidget(appearance);
    contentLayout()->addWidget(behavior);
    contentLayout()->addWidget(monitoring);
    contentLayout()->addWidget(integrations);
    contentLayout()->addStretch(1);
}

} // namespace netmon::ui
