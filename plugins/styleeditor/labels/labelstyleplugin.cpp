#include "labelstyleplugin.h"

#include "labelstyleproperties.h"
#include "tagstyleproperties.h"
#include "../utils/styleplugintypeutils.h"

#include "animatedwidgets/labels/clickableiconlabel.h"
#include "animatedwidgets/labels/iconlabel.h"
#include "animatedwidgets/labels/marqueelabel.h"
#include "animatedwidgets/labels/multilinelabel.h"
#include "animatedwidgets/labels/tagwidget.h"

#include <QDynamicPropertyChangeEvent>

using animatedwidgets::ButtonState;
using animatedwidgets::styleeditor::StyleEditorWidgetType;
using animatedwidgets::styleeditor::StyleWidgetTypeOptions;

namespace {

class ClickableIconLabelPreview final : public animatedwidgets::ClickableIconLabel {
public:
    using ClickableIconLabel::ClickableIconLabel;

protected:
    ButtonState contentState() const override {
        if (!isEnabled())
            return ButtonState::Disabled;

        switch (property("styleEditorState").toInt()) {
            case 1:
                return ButtonState::Hover;
            case 2:
                return ButtonState::Pressed;
            case 4:
                return ButtonState::Checked;
            default:
                return ClickableIconLabel::contentState();
        }
    }

    bool event(QEvent* event) override {
        if (event->type() == QEvent::DynamicPropertyChange
            && static_cast<QDynamicPropertyChangeEvent*>(event)->propertyName() == "styleEditorState")
            refreshContentColor();
        return ClickableIconLabel::event(event);
    }
};

} // namespace

QString LabelStylePlugin::pluginId() const {
    return QStringLiteral("animatedwidgets.labels");
}

QString LabelStylePlugin::pluginName() const {
    return QStringLiteral("Animated Widgets Labels");
}

QList<StyleEditorWidgetType> LabelStylePlugin::widgetTypes() const {
    const QString category = QStringLiteral("Labels");
    constexpr double categoryOrder = 150.0;

    StyleWidgetTypeOptions iconLabel;
    iconLabel.id = QStringLiteral("iconlabel");
    iconLabel.name = QStringLiteral("Icon Label");
    iconLabel.category = category;
    iconLabel.categoryOrder = categoryOrder;
    iconLabel.order = 100.0;
    iconLabel.suggestedSize = QSize(150, 32);
    iconLabel.defineProperties = &LabelStyleProperties::iconLabel;

    StyleWidgetTypeOptions clickableIconLabel;
    clickableIconLabel.id = QStringLiteral("clickableiconlabel");
    clickableIconLabel.name = QStringLiteral("Clickable Icon Label");
    clickableIconLabel.category = category;
    clickableIconLabel.categoryOrder = categoryOrder;
    clickableIconLabel.order = 200.0;
    clickableIconLabel.suggestedSize = QSize(150, 32);
    clickableIconLabel.defineProperties = &LabelStyleProperties::clickableIconLabel;

    StyleWidgetTypeOptions multilineLabel;
    multilineLabel.id = QStringLiteral("multilinelabel");
    multilineLabel.name = QStringLiteral("Multiline Label");
    multilineLabel.category = category;
    multilineLabel.categoryOrder = categoryOrder;
    multilineLabel.order = 300.0;
    multilineLabel.suggestedSize = QSize(200, 64);
    multilineLabel.defineProperties = &LabelStyleProperties::multilineLabel;

    StyleWidgetTypeOptions marqueeLabel;
    marqueeLabel.id = QStringLiteral("marqueelabel");
    marqueeLabel.name = QStringLiteral("Marquee Label");
    marqueeLabel.category = category;
    marqueeLabel.categoryOrder = categoryOrder;
    marqueeLabel.order = 400.0;
    marqueeLabel.suggestedSize = QSize(220, 36);
    marqueeLabel.defineProperties = &LabelStyleProperties::marqueeLabel;

    StyleWidgetTypeOptions tagWidget;
    tagWidget.id = QStringLiteral("tagwidget");
    tagWidget.name = QStringLiteral("Tag Widget");
    tagWidget.category = category;
    tagWidget.categoryOrder = categoryOrder;
    tagWidget.order = 500.0;
    tagWidget.suggestedSize = QSize(130, 32);
    tagWidget.defineProperties = &TagStyleProperties::tagWidget;

    auto clickableType = StylePluginTypeUtils::create<animatedwidgets::ClickableIconLabel>(clickableIconLabel);
    clickableType.create = [](QWidget* parent) {
        auto* widget = new ClickableIconLabelPreview(parent);
        widget->setText(QStringLiteral("Preview"));
        return widget;
    };

    return {
        StylePluginTypeUtils::create<animatedwidgets::IconLabel>(iconLabel, [](animatedwidgets::IconLabel* widget) {
            widget->setText(QStringLiteral("Preview"));
        }),
        clickableType,
        StylePluginTypeUtils::create<animatedwidgets::MultilineLabel>(multilineLabel, [](animatedwidgets::MultilineLabel* widget) {
            widget->setText(QStringLiteral("Explore the coastal trail, from the visitor center to the old lighthouse and beyond."));
        }),
        StylePluginTypeUtils::create<animatedwidgets::MarqueeLabel>(marqueeLabel, [](animatedwidgets::MarqueeLabel* widget) {
            widget->setText(QStringLiteral("The coastal shuttle leaves from the visitor center every thirty minutes."));
        }),
        StylePluginTypeUtils::create<animatedwidgets::TagWidget>(tagWidget, [](animatedwidgets::TagWidget* widget) {
            widget->setText(QStringLiteral("Preview"));
        })
    };
}
