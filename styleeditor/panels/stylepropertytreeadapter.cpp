#include "stylepropertytreeadapter.h"

#include "styleeffectaddrow.h"
#include "styleeffectrow.h"
#include "stylepropertygrouprow.h"
#include "stylepropertyrow.h"
#include "stylepropertytreemodel.h"

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyType;

namespace {

constexpr viv::WidgetType kGroupWidgetType = 0;
constexpr viv::WidgetType kEffectItemWidgetType = 100;
constexpr viv::WidgetType kAddEffectWidgetType = 101;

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

    const StylePropertyTreeModel::RowKind kind = m_model->rowKind(index);
    if (kind == StylePropertyTreeModel::RowKind::EffectItem)
        return kEffectItemWidgetType;
    if (kind == StylePropertyTreeModel::RowKind::AddEffect)
        return kAddEffectWidgetType;

    const StyleProperty* property = m_model->propertyForIndex(index);
    return property ? widgetTypeForProperty(property->type) : widgetTypeForProperty(StylePropertyType::Text);
}

QWidget* StylePropertyTreeAdapter::createWidget(viv::WidgetType type, QWidget* parent) {
    if (type == kGroupWidgetType)
        return new StylePropertyGroupRow(parent);

    if (type == kEffectItemWidgetType) {
        auto* row = new StyleEffectRow(parent);
        connect(row, &StyleEffectRow::settingsRequested, this, &StylePropertyTreeAdapter::effectSettingsRequested);
        connect(row, &StyleEffectRow::removeRequested, this, &StylePropertyTreeAdapter::effectRemoveRequested);
        return row;
    }

    if (type == kAddEffectWidgetType) {
        auto* row = new StyleEffectAddRow(parent);
        connect(row, &StyleEffectAddRow::addRequested, this, &StylePropertyTreeAdapter::effectAddRequested);
        return row;
    }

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

    if (type == kEffectItemWidgetType) {
        const QString effectId = index.data(StylePropertyTreeModel::EffectIdRole).toString();
        static_cast<StyleEffectRow*>(widget)->bind(effectId, index.data().toString());
        return;
    }

    if (type == kAddEffectWidgetType) {
        static_cast<StyleEffectAddRow*>(widget)->bind(index.data(StylePropertyTreeModel::EnabledRole).toBool());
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
    else if (type == kEffectItemWidgetType)
        static_cast<StyleEffectRow*>(widget)->unbind();
    else if (type == kAddEffectWidgetType)
        static_cast<StyleEffectAddRow*>(widget)->unbind();
    else
        static_cast<StylePropertyRow*>(widget)->unbind();
}

QSize StylePropertyTreeAdapter::estimatedSize(viv::WidgetType type, const QModelIndex&) const {
    if (type == kGroupWidgetType || type == kAddEffectWidgetType)
        return QSize(240, 32);
    if (type == kEffectItemWidgetType)
        return QSize(240, 30);
    if (propertyTypeForWidget(type) == StylePropertyType::Alignment)
        return QSize(240, 58);
    return QSize(240, 30);
}
