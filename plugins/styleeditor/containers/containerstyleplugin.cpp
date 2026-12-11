#include "containerstyleplugin.h"

#include "containerstyleproperties.h"
#include "../utils/styleplugintypeutils.h"
#include "animatedwidgets/containers/cardbox.h"

#include <QLabel>
#include <QVBoxLayout>

using animatedwidgets::styleeditor::StyleEditorWidgetType;
using animatedwidgets::styleeditor::StyleWidgetTypeOptions;

QString ContainerStylePlugin::pluginId() const {
    return QStringLiteral("animatedwidgets.containers");
}

QString ContainerStylePlugin::pluginName() const {
    return QStringLiteral("Animated Widgets Containers");
}

QList<StyleEditorWidgetType> ContainerStylePlugin::widgetTypes() const {
    StyleWidgetTypeOptions cardBox;
    cardBox.id = QStringLiteral("cardbox");
    cardBox.name = QStringLiteral("Card Box");
    cardBox.category = QStringLiteral("Containers");
    cardBox.categoryOrder = 1100.0;
    cardBox.order = 100.0;
    cardBox.suggestedSize = QSize(280, 180);
    cardBox.defineProperties = &ContainerStyleProperties::cardBox;

    return {
        StylePluginTypeUtils::create<animatedwidgets::CardBox>(cardBox, [](animatedwidgets::CardBox* widget) {
            auto* layout = new QVBoxLayout(widget);
            layout->setContentsMargins(0, 0, 0, 0);
            layout->setSpacing(6);
            auto* title = new QLabel(QStringLiteral("Card Box"), widget);
            QFont titleFont = title->font();
            titleFont.setBold(true);
            title->setFont(titleFont);
            auto* subtitle = new QLabel(QStringLiteral("Shadow & frosted glass container"), widget);
            subtitle->setWordWrap(true);
            layout->addWidget(title);
            layout->addWidget(subtitle);
            layout->addStretch(1);
        })
    };
}
