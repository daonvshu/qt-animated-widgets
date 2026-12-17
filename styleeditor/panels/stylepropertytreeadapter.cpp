#include "stylepropertytreeadapter.h"

#include "stylepropertygrouprow.h"
#include "stylepropertyrow.h"
#include "stylepropertytreemodel.h"

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyType;

namespace {

constexpr viv::WidgetType kGroupWidgetType = 0;

viv::WidgetType widgetTypeForProperty(StylePropertyType type) {
    if (type == StylePropertyType::KeySequence)
        type = StylePropertyType::Text;
    return static_cast<viv::WidgetType>(type) + 1;
}

StylePropertyType propertyTypeForWidget(viv::WidgetType type) {
    return static_cast<StylePropertyType>(type - 1);
}

} // namespace

StylePropertyTreeAdapter::StylePropertyTreeAdapter(const StylePropertyTreeModel* model, QObject* parent)
    : QObject(parent)
    , m_model(model)
{
}

viv::WidgetType StylePropertyTreeAdapter::widgetType(const QModelIndex& index) const {
    if (!index.isValid() || !index.parent().isValid() || !m_model)
        return kGroupWidgetType;

    const StyleProperty* property = m_model->propertyForIndex(index);
    return property ? widgetTypeForProperty(property->type) : widgetTypeForProperty(StylePropertyType::Text);
}

QWidget* StylePropertyTreeAdapter::createWidget(viv::WidgetType type, QWidget* parent) {
    if (type == kGroupWidgetType)
        return new StylePropertyGroupRow(parent);

    auto* row = new StylePropertyRow(propertyTypeForWidget(type), parent);
    connect(row, &StylePropertyRow::valueEdited, this, &StylePropertyTreeAdapter::valueEdited);
    connect(row, &StylePropertyRow::colorRequested, this, &StylePropertyTreeAdapter::colorRequested);
    connect(row, &StylePropertyRow::iconRequested, this, &StylePropertyTreeAdapter::iconRequested);
    connect(row, &StylePropertyRow::stringListRequested, this, &StylePropertyTreeAdapter::stringListRequested);
    connect(row, &StylePropertyRow::surfaceFillRequested, this, &StylePropertyTreeAdapter::surfaceFillRequested);
    connect(row, &StylePropertyRow::resetRequested, this, &StylePropertyTreeAdapter::resetRequested);
    return row;
}

void StylePropertyTreeAdapter::bindWidget(viv::WidgetType type, QWidget* widget, const QModelIndex& index) {
    if (type == kGroupWidgetType) {
        static_cast<StylePropertyGroupRow*>(widget)->bind(index);
        return;
    }

    auto* row = static_cast<StylePropertyRow*>(widget);
    if (!m_model) {
        row->unbind();
        return;
    }

    const StyleProperty* property = m_model->propertyForIndex(index);
    if (!property) {
        row->unbind();
        return;
    }

    const QString previewPath = index.data(StylePropertyTreeModel::IconPreviewPathRole).toString();
    const bool enabled = index.data(StylePropertyTreeModel::EnabledRole).toBool();
    row->bind(*property, previewPath, enabled);
}

void StylePropertyTreeAdapter::unbindWidget(viv::WidgetType type, QWidget* widget, const QModelIndex&) {
    if (type == kGroupWidgetType)
        static_cast<StylePropertyGroupRow*>(widget)->unbind();
    else
        static_cast<StylePropertyRow*>(widget)->unbind();
}

QSize StylePropertyTreeAdapter::estimatedSize(viv::WidgetType type, const QModelIndex&) const {
    if (type == kGroupWidgetType)
        return QSize(240, 32);
    if (propertyTypeForWidget(type) == StylePropertyType::Alignment)
        return QSize(240, 58);
    return QSize(240, 30);
}
