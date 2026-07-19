#include "QtUI/pages/FirewallPage.h"

#include "QtUI/controllers/FirewallStatusQuery.h"
#include "QtUI/theme/ThemeManager.h"
#include "QtUI/widgets/Card.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>

namespace netmon::ui {

namespace {

// A profile status card: title + big colored On/Off value.
Card* makeProfileCard(const QString& title, QLabel** valueOut, QWidget* parent) {
    auto* card = new Card(title, "Firewall profile", parent);
    auto* value = new QLabel("…", card);
    value->setObjectName("CardMetric");
    card->addBodyWidget(value);
    card->bodyLayout()->addStretch(1);
    *valueOut = value;
    return card;
}

} // namespace

FirewallPage::FirewallPage(QWidget* parent)
    : Page("Firewall", "Windows Firewall status (read-only)", parent) {
    auto* grid = new QGridLayout();
    grid->setSpacing(20);

    grid->addWidget(makeProfileCard("Domain", &domainValue_, this), 0, 0);
    grid->addWidget(makeProfileCard("Private", &privateValue_, this), 0, 1);
    grid->addWidget(makeProfileCard("Public", &publicValue_, this), 0, 2);

    auto* rulesCard = new Card("Rules", "Configured firewall rules", this);
    auto* rulesRow = new QHBoxLayout();
    rulesRow->setSpacing(32);
    auto* totalBlock = new QVBoxLayout();
    rulesValue_ = new QLabel("…", rulesCard);
    rulesValue_->setObjectName("CardMetric");
    auto* totalCap = new QLabel("TOTAL", rulesCard);
    totalCap->setObjectName("SummaryCaption");
    totalBlock->addWidget(rulesValue_);
    totalBlock->addWidget(totalCap);
    auto* enabledBlock = new QVBoxLayout();
    enabledRulesValue_ = new QLabel("…", rulesCard);
    enabledRulesValue_->setObjectName("CardMetric");
    auto* enabledCap = new QLabel("ENABLED", rulesCard);
    enabledCap->setObjectName("SummaryCaption");
    enabledBlock->addWidget(enabledRulesValue_);
    enabledBlock->addWidget(enabledCap);
    rulesRow->addLayout(totalBlock);
    rulesRow->addLayout(enabledBlock);
    rulesRow->addStretch(1);
    rulesCard->bodyLayout()->addLayout(rulesRow);
    rulesCard->bodyLayout()->addStretch(1);
    grid->addWidget(rulesCard, 1, 0, 1, 3);

    grid->setRowStretch(0, 1);
    grid->setRowStretch(1, 1);
    contentLayout()->addLayout(grid, 1);

    auto* note = new QLabel(
        "Rule management (per-app allow/block) requires elevation and is on the roadmap.",
        this);
    note->setObjectName("CardCaption");
    contentLayout()->addWidget(note);

    refresh();
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &FirewallPage::refresh);
    timer->start(30000);
}

void FirewallPage::refresh() {
    const Palette& p = ThemeManager::instance().palette();
    const FirewallStatus status = QueryFirewallStatus();

    auto apply = [&](QLabel* label, bool enabled) {
        label->setText(status.queried ? (enabled ? "On" : "Off") : "N/A");
        const QColor c = !status.queried ? p.textMuted : (enabled ? p.success : p.error);
        label->setStyleSheet(QString("color: %1;").arg(c.name()));
    };
    apply(domainValue_, status.domainEnabled);
    apply(privateValue_, status.privateEnabled);
    apply(publicValue_, status.publicEnabled);

    rulesValue_->setText(status.queried ? QString::number(status.ruleCount) : "N/A");
    enabledRulesValue_->setText(
        status.queried ? QString::number(status.enabledRuleCount) : "N/A");
}

} // namespace netmon::ui
