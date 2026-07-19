#include "QtUI/pages/PlaceholderPage.h"

#include "QtUI/theme/ThemeManager.h"
#include "QtUI/util/SvgIconProvider.h"
#include "QtUI/widgets/Card.h"

#include <QLabel>
#include <QVBoxLayout>

namespace netmon::ui {

PlaceholderPage::PlaceholderPage(const QString& title, const QString& subtitle,
                                 const QString& iconName, QWidget* parent)
    : Page(title, subtitle, parent) {
    const Palette& p = ThemeManager::instance().palette();

    auto* card = new Card(this);
    auto* inner = new QWidget(card);
    auto* layout = new QVBoxLayout(inner);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(14);

    auto* icon = new QLabel(inner);
    icon->setAlignment(Qt::AlignCenter);
    icon->setPixmap(SvgIconProvider::instance().pixmap(
        iconName, p.textMuted, QSize(48, 48), devicePixelRatioF()));
    layout->addWidget(icon);

    auto* message = new QLabel(QString("%1 is coming soon.").arg(title), inner);
    message->setObjectName("CardCaption");
    message->setAlignment(Qt::AlignCenter);
    layout->addWidget(message);

    card->addBodyWidget(inner, 1);
    contentLayout()->addWidget(card, 1);
}

} // namespace netmon::ui
