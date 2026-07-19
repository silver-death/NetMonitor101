#include "QtUI/pages/DashboardPage.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"
#include "QtUI/widgets/Card.h"
#include "QtUI/widgets/GaugeWidget.h"
#include "QtUI/widgets/GraphWidget.h"
#include "QtUI/widgets/MeterBar.h"
#include "QtUI/widgets/SegmentedControl.h"
#include "QtUI/widgets/StatColumn.h"
#include "QtUI/widgets/WorldMapWidget.h"
#include "QtUI/widgets/DataTable.h"
#include "QtUI/models/AppConnModel.h"

#include <QHeaderView>

#include <QActionGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace netmon::ui {

namespace {

// Thin vertical divider between data columns.
QFrame* makeDivider() {
    auto* line = new QFrame();
    line->setObjectName("VDivider");
    line->setFrameShape(QFrame::NoFrame);
    line->setFixedWidth(1);
    return line;
}

// A small pill button (icon + label) for the toolbar. The icon is re-tinted
// on theme changes -- a baked-once pixmap keeps the old mode's color and can
// become invisible against the new surfaces.
QPushButton* makeChip(const QString& iconName, const QString& text) {
    auto* button = new QPushButton(text);
    button->setObjectName("Chip");
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedHeight(34);
    auto applyIcon = [button, iconName] {
        button->setIcon(SvgIconProvider::instance().icon(
            iconName, ThemeManager::instance().palette().textSecondary, QSize(16, 16)));
    };
    applyIcon();
    QObject::connect(&ThemeManager::instance(), &ThemeManager::themeChanged,
                     button, applyIcon);
    return button;
}

} // namespace

DashboardPage::DashboardPage(QWidget* parent)
    : Page("", "", parent) { // headerless: toolbar is the topmost row

    // --- Toolbar: filter | view toggle | range ---
    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);

    auto* filterChip = makeChip("filter", "Filter");
    buildFilterMenu(filterChip);
    toolbar->addWidget(filterChip);
    toolbar->addStretch(1);

    auto* viewToggle = new SegmentedControl(this);
    viewToggle->addSegment("activity", "Graph");
    viewToggle->addSegment("columns", "Columns");
    viewToggle->addSegment("globe", "Map");
    viewToggle->setCurrentIndex(2); // default to the world-map view
    toolbar->addWidget(viewToggle);

    toolbar->addStretch(1);
    auto* rangeChip = makeChip("chevron-down", "5 Minutes");
    buildRangeMenu(rangeChip);
    toolbar->addWidget(rangeChip);

    contentLayout()->addLayout(toolbar);

    // --- View stack: graph / columns / globe ---
    viewStack_ = new QStackedWidget(this);
    // A stacked widget does not reliably propagate its pages' minimum height,
    // so pin a floor and let it expand to fill the page.
    viewStack_->setMinimumHeight(360);
    viewStack_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    viewStack_->addWidget(buildGraphView());   // 0
    viewStack_->addWidget(buildColumnsView()); // 1
    viewStack_->addWidget(buildGlobeView());   // 2
    viewStack_->setCurrentIndex(2);
    contentLayout()->addWidget(viewStack_, 1);

    connect(viewToggle, &SegmentedControl::currentChanged,
            viewStack_, &QStackedWidget::setCurrentIndex);

    // --- Summary strip + timeline ---
    contentLayout()->addWidget(buildSummaryStrip());
    contentLayout()->addWidget(buildTimeline());
}

void DashboardPage::buildFilterMenu(QPushButton* chip) {
    auto* menu = new QMenu(chip);
    auto* group = new QActionGroup(menu);
    group->setExclusive(true);

    const QPair<QString, int> options[] = {
        {"All traffic", 0}, {"TCP only", 1}, {"UDP only", 2}};
    for (const auto& [label, mode] : options) {
        QAction* action = menu->addAction(label);
        action->setCheckable(true);
        action->setChecked(mode == 0);
        group->addAction(action);
        const int m = mode;
        connect(action, &QAction::triggered, this, [this, chip, label = label, m] {
            chip->setText(m == 0 ? "Filter" : label);
            emit protocolFilterChanged(m);
        });
    }

    connect(chip, &QPushButton::clicked, chip, [chip, menu] {
        menu->popup(chip->mapToGlobal(QPoint(0, chip->height() + 6)));
    });
}

void DashboardPage::buildRangeMenu(QPushButton* chip) {
    auto* menu = new QMenu(chip);
    auto* group = new QActionGroup(menu);
    group->setExclusive(true);

    // Display window presets, GlassWire-style. Only the label changes for
    // now -- history depth is a fixed rolling window until persistence lands.
    const QString options[] = {"5 Minutes", "3 Hours", "24 Hours",
                               "Last 7 Days", "Last 30 Days"};
    for (const QString& label : options) {
        QAction* action = menu->addAction(label);
        action->setCheckable(true);
        action->setChecked(label == "5 Minutes");
        group->addAction(action);
        connect(action, &QAction::triggered, this,
                [chip, label] { chip->setText(label); });
    }

    connect(chip, &QPushButton::clicked, chip, [chip, menu] {
        menu->popup(chip->mapToGlobal(QPoint(0, chip->height() + 6)));
    });
}

QWidget* DashboardPage::buildColumnsView() {
    auto* card = new Card(this);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* row = new QHBoxLayout();
    row->setContentsMargins(6, 4, 6, 4);
    row->setSpacing(18);
    row->setAlignment(Qt::AlignTop);

    appsColumn_ = new StatColumn("Apps", card);
    hostsColumn_ = new StatColumn("Hosts", card);
    servicesColumn_ = new StatColumn("Traffic Type", card);
    statesColumn_ = new StatColumn("Countries", card);

    row->addWidget(appsColumn_, 1);
    row->addWidget(makeDivider());
    row->addWidget(hostsColumn_, 1);
    row->addWidget(makeDivider());
    row->addWidget(servicesColumn_, 1);
    row->addWidget(makeDivider());
    row->addWidget(statesColumn_, 1);

    card->bodyLayout()->addLayout(row, 1);
    return card;
}

QWidget* DashboardPage::buildGraphView() {
    auto* card = new Card("Live Traffic", "Active connections over time", this);
    bigGraph_ = new GraphWidget(card);
    bigGraphSeries_ = bigGraph_->addSeries("Connections",
                                           ThemeManager::instance().palette().accent, true);
    card->addBodyWidget(bigGraph_, 1);
    return card;
}

QWidget* DashboardPage::buildGlobeView() {
    auto* card = new Card(this);
    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(16);

    // Left: live app -> destination-country table.
    appConnModel_ = new AppConnModel(this);
    auto* table = new DataTable(card);
    table->setSourceModel(appConnModel_);
    table->setFixedWidth(470);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // Reserve the vertical scrollbar from the start so the stretch column
    // doesn't over-allocate and push the action icons off the right edge.
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    auto* hh = table->horizontalHeader();
    hh->setStretchLastSection(false);
    hh->setSectionResizeMode(AppConnModel::ColApp, QHeaderView::Stretch);
    hh->setSectionResizeMode(AppConnModel::ColCountry, QHeaderView::Fixed);
    hh->setSectionResizeMode(AppConnModel::ColCount, QHeaderView::Fixed);
    hh->setSectionResizeMode(AppConnModel::ColOpen, QHeaderView::Fixed);
    hh->setSectionResizeMode(AppConnModel::ColScan, QHeaderView::Fixed);
    hh->resizeSection(AppConnModel::ColCountry, 112);
    hh->resizeSection(AppConnModel::ColCount, 42);
    hh->resizeSection(AppConnModel::ColOpen, 42);
    hh->resizeSection(AppConnModel::ColScan, 42);
    row->addWidget(table);

    // Open-location / VirusTotal actions on the action columns.
    connect(table, &DataTable::clicked, this, [this](const QModelIndex& index) {
        const QString path = index.data(AppConnModel::PathRole).toString();
        if (path.isEmpty()) return;
        if (index.column() == AppConnModel::ColOpen) {
            emit openLocationRequested(path);
        } else if (index.column() == AppConnModel::ColScan) {
            const QString app = index.siblingAtColumn(AppConnModel::ColApp).data().toString();
            emit scanRequested(app, path);
        }
    });

    // Right: the big world map.
    map_ = new WorldMapWidget(card);
    row->addWidget(map_, 1);

    card->bodyLayout()->addLayout(row, 1);
    return card;
}

QWidget* DashboardPage::buildSummaryStrip() {
    const Palette& p = ThemeManager::instance().palette();

    auto* card = new Card(this);
    card->setFixedHeight(158);
    auto* row = new QHBoxLayout();
    row->setContentsMargins(10, 2, 14, 2);
    row->setSpacing(20);

    gauge_ = new GaugeWidget(card);
    gauge_->setCaption("Connections");
    gauge_->setFixedSize(170, 118);
    row->addWidget(gauge_);

    row->addWidget(makeDivider());

    // A KPI tile: colored icon + caption on top, a large value below.
    // The centered stack reads as a proper stat card and lets the tiles
    // spread evenly across the strip (no dead space in the middle).
    auto makeKpi = [&](const QString& icon, const QString& caption,
                       const QColor& color, QLabel*& outValue) {
        auto* wrap = new QWidget(card);
        auto* v = new QVBoxLayout(wrap);
        v->setContentsMargins(4, 0, 4, 0);
        v->setSpacing(3);
        v->addStretch(1);

        auto* capRow = new QHBoxLayout();
        capRow->setSpacing(7);
        capRow->addStretch(1);
        auto* ic = new QLabel(wrap);
        ic->setPixmap(SvgIconProvider::instance().pixmap(
            icon, color, QSize(15, 15), devicePixelRatioF()));
        auto* cap = new QLabel(caption, wrap);
        cap->setObjectName("SummaryCaption");
        capRow->addWidget(ic);
        capRow->addWidget(cap);
        capRow->addStretch(1);
        v->addLayout(capRow);

        outValue = new QLabel("0", wrap);
        outValue->setObjectName("KpiValue");
        outValue->setAlignment(Qt::AlignCenter);
        v->addWidget(outValue);
        v->addStretch(1);
        return wrap;
    };

    row->addWidget(makeKpi("download", "TCP", p.info, tcpLabel_), 1);
    row->addWidget(makeDivider());
    row->addWidget(makeKpi("upload", "UDP", p.accent, udpLabel_), 1);

    row->addWidget(makeDivider());

    // WAN / LAN meters.
    auto* meters = new QVBoxLayout();
    meters->setSpacing(14);
    meters->addStretch(1);
    wanMeter_ = new MeterBar("WAN", p.warning, card);
    lanMeter_ = new MeterBar("LAN", p.accent, card);
    wanMeter_->setMinimumWidth(240);
    lanMeter_->setMinimumWidth(240);
    meters->addWidget(wanMeter_);
    meters->addWidget(lanMeter_);
    meters->addStretch(1);
    row->addLayout(meters, 2);

    card->bodyLayout()->addLayout(row, 1);
    return card;
}

QWidget* DashboardPage::buildTimeline() {
    auto* card = new Card(this);
    card->setFixedHeight(92);
    timeline_ = new GraphWidget(card);
    timelineSeries_ = timeline_->addSeries("Total",
                                           ThemeManager::instance().palette().accent, true);
    card->addBodyWidget(timeline_, 1);
    return card;
}

void DashboardPage::updateData(const DashboardData& snapshot) {
    appsColumn_->setRows(snapshot.apps);
    hostsColumn_->setRows(snapshot.hosts);
    servicesColumn_->setRows(snapshot.services);
    statesColumn_->setRows(snapshot.states);

    // Adaptive gauge scale: grow to the largest total seen, with headroom.
    gaugeScale_ = std::max<qint64>(gaugeScale_,
                                   static_cast<qint64>(snapshot.total * 1.25) + 1);
    gauge_->setValue(snapshot.total, gaugeScale_);

    tcpLabel_->setText(QString::number(snapshot.tcp));
    udpLabel_->setText(QString::number(snapshot.udp));

    wanMeter_->setValue(snapshot.wan, std::max(1, snapshot.total));
    lanMeter_->setValue(snapshot.lan, std::max(1, snapshot.total));

    if (bigGraphSeries_ >= 0) bigGraph_->setSeriesData(bigGraphSeries_, snapshot.history);
    if (timelineSeries_ >= 0) timeline_->setSeriesData(timelineSeries_, snapshot.history);

    if (map_) map_->setEndpoints(snapshot.geo);
    if (appConnModel_) appConnModel_->setRows(snapshot.appConns);
}

} // namespace netmon::ui
