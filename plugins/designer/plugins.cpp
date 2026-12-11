#include "plugins.h"

#include "buttons/variantbuttonplugin.h"
#include "calendars/calendarplugin.h"
#include "comboboxes/comboboxplugin.h"
#include "containers/cardboxplugin.h"
#include "inputs/inputplugin.h"
#include "labels/labelplugin.h"
#include "progressbars/progressbar2plugin.h"
#include "progressbars/progressbarplugin.h"
#include "sliders/rangesliderplugin.h"
#include "sliders/slider2plugin.h"
#include "sliders/sliderplugin.h"
#include "switches/switchplugin.h"
#include "tags/tagplugin.h"

AnimatedWidgetsDesignerPlugin::AnimatedWidgetsDesignerPlugin(QObject* parent)
    : QObject(parent)
{
    for (int kind = 0; kind < 10; ++kind) {
        m_widgets.append(new VariantButtonPlugin(kind, this));
    }
    m_widgets.append(new SwitchPlugin(this));
    m_widgets.append(new ProgressBarPlugin(this));
    m_widgets.append(new ProgressBar2Plugin(this));
    m_widgets.append(new SliderPlugin(this));
    m_widgets.append(new Slider2Plugin(this));
    m_widgets.append(new RangeSliderPlugin(this));
    m_widgets.append(new LabelPlugin(LabelPlugin::Kind::Icon, this));
    m_widgets.append(new LabelPlugin(LabelPlugin::Kind::ClickableIcon, this));
    m_widgets.append(new LabelPlugin(LabelPlugin::Kind::Multiline, this));
    m_widgets.append(new LabelPlugin(LabelPlugin::Kind::Marquee, this));
    for (int kind = 0; kind < 13; ++kind) {
        m_widgets.append(new InputPlugin(kind, this));
    }
    for (int kind = 0; kind < 7; ++kind) {
        m_widgets.append(new ComboBoxPlugin(kind, this));
    }
    m_widgets.append(new TagPlugin(this));
    m_widgets.append(new CardBoxPlugin(this));
    for (int kind = 0; kind < 4; ++kind)
        m_widgets.append(new CalendarPlugin(kind, this));
}

QList<QDesignerCustomWidgetInterface*> AnimatedWidgetsDesignerPlugin::customWidgets() const {
    return m_widgets;
}
