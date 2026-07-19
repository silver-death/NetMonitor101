#include "QtUI/pages/NetworkPage.h"

#include "Network/AdapterEnumerator.h"
#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"
#include "QtUI/widgets/Card.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>

namespace netmon::ui {

namespace {

QString speedText(quint64 bps) {
    if (bps == 0) return "—";
    if (bps >= 1000000000ULL) return QString::number(bps / 1000000000.0, 'g', 3) + " Gbps";
    if (bps >= 1000000ULL) return QString::number(bps / 1000000.0, 'g', 3) + " Mbps";
    return QString::number(bps / 1000.0, 'g', 3) + " Kbps";
}

} // namespace

NetworkPage::NetworkPage(QWidget* parent)
    : Page("Network", "Adapters and interface details", parent) {
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->viewport()->setAutoFillBackground(false);

    auto* host = new QWidget(scroll);
    host->setAutoFillBackground(false);
    listLayout_ = new QVBoxLayout(host);
    listLayout_->setContentsMargins(0, 0, 12, 0);
    listLayout_->setSpacing(16);
    listLayout_->addStretch(1);

    scroll->setWidget(host);
    contentLayout()->addWidget(scroll, 1);

    refresh();

    // Adapters change rarely; refresh once a minute.
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &NetworkPage::refresh);
    timer->start(60000);
}

void NetworkPage::refresh() {
    // Clear previous cards (everything but the trailing stretch).
    while (listLayout_->count() > 1) {
        QLayoutItem* item = listLayout_->takeAt(0);
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }

    const Palette& p = ThemeManager::instance().palette();
    const auto adapters = netmon::EnumerateAdapters();

    int inserted = 0;
    for (const auto& a : adapters) {
        if (a.isLoopback) continue; // not interesting for monitoring

        auto* card = new Card(QString::fromStdWString(a.name),
                              QString::fromStdWString(a.description), this);

        auto* row = new QHBoxLayout();
        row->setSpacing(24);

        // Status + link speed + addresses, one compact block each.
        auto addBlock = [&](const QString& caption, const QString& value,
                            const QColor& valueColor = QColor()) {
            auto* block = new QVBoxLayout();
            block->setSpacing(2);
            auto* cap = new QLabel(caption.toUpper(), card);
            cap->setObjectName("SummaryCaption");
            auto* val = new QLabel(value, card);
            val->setObjectName("SummaryValue");
            if (valueColor.isValid()) {
                val->setStyleSheet(QString("color: %1;").arg(valueColor.name()));
            }
            block->addWidget(cap);
            block->addWidget(val);
            row->addLayout(block);
        };

        addBlock("Status", a.isUp ? "Up" : "Down", a.isUp ? p.success : p.error);
        addBlock("Type", a.isWireless ? "Wi-Fi" : "Ethernet");
        addBlock("Link Speed", speedText(a.receiveSpeedBps));

        QString v4 = "—";
        if (!a.ipv4Addresses.empty()) {
            QStringList list;
            for (const auto& ip : a.ipv4Addresses) list << QString::fromStdWString(ip);
            v4 = list.join("  ·  ");
        }
        addBlock("IPv4", v4);

        row->addStretch(1);
        card->bodyLayout()->addLayout(row);

        listLayout_->insertWidget(inserted++, card);
    }

    if (inserted == 0) {
        auto* empty = new QLabel("No active network adapters found.", this);
        empty->setObjectName("CardCaption");
        listLayout_->insertWidget(0, empty);
    }
}

} // namespace netmon::ui
